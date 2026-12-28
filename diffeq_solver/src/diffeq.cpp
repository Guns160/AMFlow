#include "diffeq.hpp"
#include "io.hpp"

namespace desolver {

static bool is_delim(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '^' || c == '(' || c == ')';
}

static bool find_imag_unit(const std::string& s) {
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] != 'I') continue;
        
        bool left_ok = (i == 0) || is_delim(s[i-1]);
        bool right_ok = (i == s.size()-1) || is_delim(s[i+1]);
        if (left_ok && right_ok) return true;
    }
    return false;
}

bool complex_diffeq(const std::vector<std::vector<std::string>>& diffeq_s) {
    for (const auto& rows : diffeq_s) {
        for (const auto& s : rows) {
            if (find_imag_unit(s)) {
                return true;
            }
        }
    }
    return false;
}

// Tarjan's algorithm for strongly connected components for analyzing blocks
class TarjanSCC {
    int N;
    const std::vector<std::vector<bool>>* adj;
    std::vector<int> index, lowlink;
    std::vector<bool> onStack;
    std::stack<int> S;
    int currentIndex;
    std::vector<std::vector<int>> sccs;

public:
    TarjanSCC(const std::vector<std::vector<bool>>& adjMatrix) : N(adjMatrix.size()), adj(&adjMatrix), 
        index(N, -1), lowlink(N, -1), onStack(N, false), currentIndex(0) {}
    
    std::vector<std::vector<int>> run() {
        for (int v = 0; v < N; ++v) {
            if (index[v] == -1) strongConnect(v);
        }
        return sccs;
    }

private:
    void strongConnect(int v);
};

void TarjanSCC::strongConnect(int v) {
    index[v] = lowlink[v] = currentIndex++;
    S.push(v);
    onStack[v] = true;

    for (int w = 0; w < N; ++w) {
        if (!(*adj)[v][w]) continue;

        if (index[w] == -1) {
            strongConnect(w);
            lowlink[v] = std::min(lowlink[v], lowlink[w]);
        } else if (onStack[w]) {
            lowlink[v] = std::min(lowlink[v], index[w]);
        }
    }

    // If v is a root node, pop the stack and generate an SCC
    if (lowlink[v] == index[v]) {
        std::vector<int> component;
        int w;
        do {
            w = S.top(); S.pop();
            onStack[w] = false;
            component.push_back(w);
        } while (w != v);
        sccs.push_back(component);
    }
}


DiffEq::DiffEq(const Mat<std::string>& matrix, const std::unordered_map<std::string, Rational>& rules,
    const std::string& var, int workpre, int order, bool skip_prepare) {
    this->workpre = workpre;
    this->order = order;
    storage.emplace<realElem>();
    auto& Elem = std::get<realElem>(storage);

{
    ScopedTimer timer("parse", 2);
    Elem.num.resize(matrix.size());
    Elem.den.resize(matrix.size());
    for (size_t i = 0; i < matrix.size(); i++) {
        Elem.num[i].resize(matrix[i].size());
        Elem.den[i].resize(matrix[i].size());
        std::vector<bool> bool_row;

        for (size_t j = 0; j < matrix[i].size(); j++) {
            parseExpression<Rational>(matrix[i][j], Elem.num[i][j], Elem.den[i][j], rules, var);
            bool_row.push_back(Elem.num[i][j].size() != 1 || Elem.num[i][j][0] != Rational(0));
        }
        bool_matrix.push_back(bool_row);
    }
}

    if (!skip_prepare) {
        ScopedTimer timer("prepare_matrix", 2);
        prepare_matrix();

        Mat<std::vector<Rational>>().swap(Elem.num);
        Mat<std::vector<Rational>>().swap(Elem.den);
    }
}

DiffEq::DiffEq(const Mat<std::string>& matrix, const std::unordered_map<std::string, ComRat>& rules,
    const std::string& var, int workpre, int order, bool skip_prepare) {
    this->workpre = workpre;
    this->order = order;
    storage.emplace<complexElem>();
    auto& Elem = std::get<complexElem>(storage);

{
    ScopedTimer timer("parse", 2);
    Elem.num.resize(matrix.size());
    Elem.den.resize(matrix.size());
    for (size_t i = 0; i < matrix.size(); i++) {
        Elem.num[i].resize(matrix[i].size());
        Elem.den[i].resize(matrix[i].size());
        std::vector<bool> bool_row;

        for (size_t j = 0; j < matrix[i].size(); j++) {
            parseExpression<ComRat>(matrix[i][j], Elem.num[i][j], Elem.den[i][j], rules, var);
            bool_row.push_back(Elem.num[i][j].size() != 1 || Elem.num[i][j][0] != ComRat(0));
        }
        bool_matrix.push_back(bool_row);
    }
}

    if (!skip_prepare) {
        ScopedTimer timer("prepare_matrix", 2);
        prepare_matrix();

        Mat<std::vector<ComRat>>().swap(Elem.num);
        Mat<std::vector<ComRat>>().swap(Elem.den);
    }
}

void DiffEq::reset(int workpre_, int order_) {
    workpre = workpre_;
    order = order_;
}

void DiffEq::analyze_block() {
    TarjanSCC tarjan(bool_matrix);
    std::vector<std::vector<int>> sccs = tarjan.run();
    for (int i = 0; i < sccs.size(); i++) {
        // push_back the sorted sccs[i] to blocks, required by judging intersection in sort_blocks
        std::sort(sccs[i].begin(), sccs[i].end());
        blocks.push_back(sccs[i]);
    }
}

std::vector<int> DiffEq::block_subint(std::vector<int>& block) {
    std::vector<int> subint;
    for (int i = 0; i < (int)block.size(); i++) {
        for (int j = 0; j < (int)bool_matrix[block[i]].size(); j++) {
            if (bool_matrix[block[i]][j] == true || j == block[i]) {
                if (find(subint.begin(), subint.end(), j) == subint.end()) subint.push_back(j);
            }
        }
    }

    // sort subint inplace
    std::sort(subint.begin(), subint.end());
    return subint;
}

// not the same algorithm as in the original code, the blocks are ordered by their original index rather than the size of the block 
void DiffEq::sort_blocks() {
    std::vector<std::vector<int>> sorted_blocks;

    while (blocks.size() > 0) {
        // join blocks[i] to form a new std::vector
        std::vector<int> ints;
        for (int i = 0; i < blocks.size(); i++) {
            for (int j = 0; j < blocks[i].size(); j++) {
                ints.push_back(blocks[i][j]);
            }
        }
        // sort ints inplace
        std::sort(ints.begin(), ints.end());

        std::vector<int> del;
        for (int i = 0; i < blocks.size(); i++) {
            std::vector<int> subint = block_subint(blocks[i]);
            // compute the intersection of ints and subint
            std::vector<int> intersection;
            std::set_intersection(ints.begin(), ints.end(), subint.begin(), subint.end(), std::back_inserter(intersection));
            // if intersection and blocks[i] are the same, push back to sorted_blocks and delete from temp_blocks
            if (intersection == blocks[i]) {
                sorted_blocks.push_back(blocks[i]);
                del.push_back(i);
            }
        }

        // delete blocks[i] from blocks in reverse order
        for (int i = int(del.size()) - 1; i >= 0; i--) blocks.erase(blocks.begin() + del[i]);
    }
    
    blocks = sorted_blocks;

    for (int i = 0; i < blocks.size(); i++) {
        std::vector<int> subint = block_subint(blocks[i]);
        // pick out index of all the sorted_blocks (except the diagonal block) that contain subint
        std::vector<int> index;
        for (int j = 0; j < subint.size(); j++) {
            for (int k = 0; k < blocks.size(); k++) {
                if (find(blocks[k].begin(), blocks[k].end(), subint[j]) != blocks[k].end() && k != i) index.push_back(k);
            }
        }
        // sort index inplace
        std::sort(index.begin(), index.end());
        // delete duplicates
        index.erase(std::unique(index.begin(), index.end()), index.end());

        sub_blocks.push_back(index);
    }

    return ;
}

void DiffEq::nonhomo_equations_rational() {
std::visit([this](auto& Elem) {
    using PolyT = typename std::decay_t<decltype(Elem.num)>::value_type::value_type;
    using T = typename PolyT::value_type;

    for (size_t i = 0; i < blocks.size(); i++) {
        int blen = static_cast<int>(blocks[i].size());

        PolyT diagonal_lcm, sub_block_lcm, temp;
        T norm;
    {
        ScopedTimer timer("diagonal_lcm", 3);
        for (int j = 0; j < blen; j++) {
            const int row_j = blocks[i][j];
            for (int k = 0; k < blen; k++) {
                const int col_k = blocks[i][k];
                if (!bool_matrix[row_j][col_k]) continue;
                auto& den_jk = Elem.den[row_j][col_k];
                if (den_jk.size() <= 1 && !diagonal_lcm.empty()) continue;
                diagonal_lcm = lcm(diagonal_lcm, den_jk);
            }
        }
        if (diagonal_lcm.empty()) diagonal_lcm = {T(1)};
        norm = poly_first_nonzero(diagonal_lcm);
    }

    {
        ScopedTimer timer("diagonal_cancel", 3);
        Elem.ax0.push_back(Mat<PolyT>(blen, std::vector<PolyT>(blen)));
        for (int j = 0; j < blen; j++) {
            const int row_j = blocks[i][j];
            for (int k = 0; k < blen; k++) {
                const int col_k = blocks[i][k];
                if (!bool_matrix[row_j][col_k]) {
                    Elem.ax0[i][j][k] = {T(0)};
                    continue;
                }
                cancel(diagonal_lcm, Elem.num[row_j][col_k], Elem.den[row_j][col_k], Elem.ax0[i][j][k], temp);
                if (temp.size() > 1) throw std::runtime_error("nonhomo_equations_rational: diagonal_cancel failed.");
                else poly_divide(Elem.ax0[i][j][k], temp[0]);
                poly_divide(Elem.ax0[i][j][k], norm);
            }
        }
    }

        std::vector<int> subints;
        for (size_t j = 0; j < sub_blocks[i].size(); j++) {
            for (size_t k = 0; k < blocks[sub_blocks[i][j]].size(); k++) {
                subints.push_back(blocks[sub_blocks[i][j]][k]);
            }
        }
        subids.push_back(subints);

    {
        ScopedTimer timer("off_diagonal_cancel", 3);
        Elem.bn0.push_back(Mat<PolyT>(blen, std::vector<PolyT>(subints.size())));
        Elem.bd0.push_back(Mat<PolyT>(blen, std::vector<PolyT>(subints.size())));
        for (int j = 0; j < blen; j++) {
            const int row_j = blocks[i][j];
            for (size_t k = 0; k < subints.size(); k++) {
                const int col_k = subints[k];
                // Phase-2 C3: skip gcd/cancel on identically zero off-diagonal entries (~80-90% of matrix!)
                if (!bool_matrix[row_j][col_k]) {
                    Elem.bn0[i][j][k] = {T(0)};
                    Elem.bd0[i][j][k] = {T(1)};
                    continue;
                }
                cancel(diagonal_lcm, Elem.num[row_j][col_k], Elem.den[row_j][col_k], Elem.bn0[i][j][k], Elem.bd0[i][j][k]);
                if (Elem.bd0[i][j][k].size() > 1) {
                    sub_block_lcm = lcm(sub_block_lcm, Elem.bd0[i][j][k]);
                }
                T nh_norm = poly_first_nonzero(Elem.bd0[i][j][k]);
                poly_divide(Elem.bn0[i][j][k], (T)norm * nh_norm);
                poly_divide(Elem.bd0[i][j][k], nh_norm);
            }
        }
    }

        poly_divide(diagonal_lcm, norm);
        Elem.dx0.push_back(diagonal_lcm);
        // Phase-2 C3: collect the raw cell denominators (typically deg 1-3, analytically solvable in us!)
        // instead of the multiplied-out degree-11 LCMs; their union of roots & max multiplicities are identical!
        for (int j = 0; j < blen; j++) {
            const int row_j = blocks[i][j];
            for (int k = 0; k < blen; k++) {
                const int col_k = blocks[i][k];
                if (bool_matrix[row_j][col_k] && Elem.den[row_j][col_k].size() > 1) {
                    Elem.den_polys.push_back(Elem.den[row_j][col_k]);
                }
            }
            for (size_t k = 0; k < subints.size(); k++) {
                const int col_k = subints[k];
                if (bool_matrix[row_j][col_k] && Elem.den[row_j][col_k].size() > 1) {
                    Elem.den_polys.push_back(Elem.den[row_j][col_k]);
                }
            }
        }
    }
}, storage);
}

void DiffEq::get_poles() {
    ScopedTimer timer("get_poles", 2);
    poles.clear();
    rank.clear();
    const Real chop = compare_chop(ratpre);
    const mpfr_exp_t chop_exp = real_get_exp(chop);

    std::visit([this, &chop, chop_exp](auto& Elem) {
        using PolyT = typename std::decay_t<decltype(Elem.den_polys)>::value_type;
        using T = typename PolyT::value_type;

        // Phase-2 C3+: strip eta^k, divide out square-free part gcd(p, p'), and refine into
        // pairwise-coprime factors via exact polynomial GCD. Splits degree 5-12 products of
        // shared linear/quadratic/cubic denominators cleanly into deg <= 3 factors solved
        // analytically in microseconds (eliminating ~95-100% of external mpsolve forks!).
        bool has_zero_pole = false;
        std::vector<PolyT> factors;

        auto push_squarefree = [&](PolyT p) {
            trim(p);
            if (p.size() < 2) return;
            size_t lo = 0;
            while (lo < p.size() && p[lo] == T(0)) ++lo;
            if (lo > 0) {
                has_zero_pole = true;
                p.erase(p.begin(), p.begin() + lo);
            }
            if (p.size() < 2) return;
            // Make square-free: p_sf = p / gcd(p, p')
            if (p.size() >= 3) {
                PolyT dp(p.size() - 1);
                for (size_t k = 1; k < p.size(); ++k) dp[k - 1] = T(static_cast<int>(k)) * p[k];
                trim(dp);
                auto g = gcd(p, dp);
                if (g.size() > 1 && g.size() < p.size()) {
                    p = quotient(p, g);
                    trim(p);
                }
            }
            if (p.size() < 2) return;
            make_primitive(p);
            // Pairwise GCD coprime refinement against existing factors
            for (size_t idx = 0; idx < factors.size() && p.size() >= 2; ++idx) {
                auto g = gcd(p, factors[idx]);
                if (g.size() <= 1) continue;
                if (g.size() == factors[idx].size()) {
                    p = quotient(p, g);
                    trim(p);
                    if (p.size() >= 2) make_primitive(p);
                } else {
                    PolyT rem_f = quotient(factors[idx], g);
                    trim(rem_f);
                    make_primitive(rem_f);
                    factors[idx] = std::move(rem_f);
                    p = quotient(p, g);
                    trim(p);
                    if (p.size() >= 2) make_primitive(p);
                    make_primitive(g);
                    factors.push_back(std::move(g));
                }
            }
            if (p.size() >= 2) {
                for (const auto& u : factors) {
                    if (u == p) return;
                }
                factors.push_back(std::move(p));
            }
        };

        for (const auto& raw_p : Elem.den_polys) {
            if (raw_p.size() >= 2) push_squarefree(raw_p);
        }

        if (has_zero_pole) {
            poles.emplace_back(Complex(0, 0, ratpre + 10));
            rank.push_back(1);
        }

        for (size_t i = 0; i < factors.size(); i++) {
            std::vector<std::pair<Complex, int>> block_roots;
            call_mps_mpsolve(factors[i], block_roots, ratpre);
            for (size_t j = 0; j < block_roots.size(); j++) {
                bool found = false;
                for (size_t k = 0; k < poles.size(); k++) {
                    if (fast_lt_chop(block_roots[j].first - poles[k], chop, chop_exp)) {
                        found = true;
                        rank[k] = std::max(rank[k], block_roots[j].second);
                        break;
                    }
                }
                if (!found) {
                    poles.push_back(block_roots[j].first);
                    rank.push_back(block_roots[j].second);
                }
            }
        }
    }, storage);
    std::sort(poles.begin(), poles.end(), [](const Complex& a, const Complex& b) { return fast_abs_gt(b, a); });
    return ;
}

void DiffEq::prepare_matrix() {

    analyze_block();
    
    sort_blocks();

    nonhomo_equations_rational();

    return ;
}


void DiffEq::print_num(std::ostream& os) {
    os << "num:" << std::endl;
    std::visit([&](auto& Elem) {
        for (int i = 0; i < Elem.num.size(); i++) {
            for (int j = 0; j < Elem.num[i].size(); j++) {
                os << Elem.num[i][j] << "\t";
            }
            os << std::endl;
        }
        os << std::endl;
    }, storage);
    return ;
}

void DiffEq::print_den(std::ostream& os) {
    os << "den:" << std::endl;
    std::visit([&](auto& Elem) {
        for (int i = 0; i < Elem.den.size(); i++) {
            for (int j = 0; j < Elem.den[i].size(); j++) {
                os << Elem.den[i][j] << "\t";
            }
            os << std::endl;
        }
        os << std::endl;
    }, storage);
    return ;
}

void DiffEq::print_bool_matrix(std::ostream& os) {
    for (const auto& row : bool_matrix) {
        for (const auto& cell : row) os << cell << "";
        os << std::endl;
    }
    os << std::endl;
    return ;
}

void DiffEq::print_blocks(std::ostream& os) {
    for (const auto& block : blocks) {
        for (const auto& cell : block) os << cell << " ";
        os << std::endl;
    }
    os << std::endl;
    return ;
}

void DiffEq::print_sub_blocks(std::ostream& os) {
    for (const auto& block : sub_blocks) {
        for (const auto& cell : block) os << cell << " ";
        os << std::endl;
    }
    os << std::endl;
    return ;
}

void DiffEq::print_subids(std::ostream& os) {
    for (int i = 0; i < subids.size(); i++) {
        os << "subids[" << i << "]: " ;
        for (int j = 0; j < subids[i].size(); j++) {
            os << subids[i][j] << " ";
        }
        os << std::endl;
    }
    os << std::endl;
    return ;
}

void DiffEq::print_poles(std::ostream& os) {
    os << "poles:" << std::endl;
    for (int i = 0; i < poles.size(); i++) {
        os << poles[i] << "\t";
    }
    os << std::endl;
    return ;
}


// segment class for finding matching segments from ini to fin 
struct Segments {
    std::vector<Interval> segments;
    std::vector<Complex> poles_all;
    std::vector<Complex> poles_phy;
    int segpre;
    int workpre;
    int xorder;
    Real tol;

public:
    Segments(const std::vector<Complex>& poles_all, const std::vector<Complex>& poles_phy, int segpre, int workpre, int xorder) 
        : poles_all(poles_all), poles_phy(poles_phy), segpre(segpre), workpre(workpre), xorder(xorder) {
        tol = compare_chop(segpre);
    };

    void add_segment(Real ini, Real fin) ;

    void sort_segments() ;

    void determine_workingpre(std::vector<Interval>& segs) ;

    std::vector<Interval> run(Complex ini, Complex fin) ;
};

void Segments::add_segment(Real ini, Real fin) {
    if (is_zero(fin - ini, tol)) {
        return ;
    } else {
        Real start, expansion, end, radius;
        expansion = (fin + ini) / 2;

        std::vector<Complex> dist(poles_phy.size());
        for (int i = 0; i < poles_phy.size(); i++) dist[i] = poles_phy[i] - expansion;
        radius = abs(*std::min_element(dist.begin(), dist.end(), [](Complex a, Complex b) { return (abs(a) < abs(b)); }));

        start = std::max(ini, Real(expansion - radius / 2));
        end = std::min(fin, Real(expansion + radius / 2));
        segments.push_back(std::make_tuple(Complex(start, 0, workpre), Complex(expansion, 0, workpre), Complex(end, 0, workpre), workpre));

        add_segment(ini, start);
        add_segment(end, fin);
    }
}

void Segments::sort_segments() {
    // sort segments by the starting point
    std::sort(segments.begin(), segments.end(), [](const std::tuple<Complex, Complex, Complex, int>& a, 
        const std::tuple<Complex, Complex, Complex, int>& b) {
        return (std::get<0>(a).real() < std::get<0>(b).real());
    });
    // check no gap and no overlap
    Real end1, start2;
    for (int i = 0; i < segments.size() - 1; i++) {
        end1 = std::get<2>(segments[i]).real();
        start2 = std::get<0>(segments[i + 1]).real();
        if (end1 < start2 - tol) {
            mhandler << "Warning: gap found between segments " << std::get<0>(segments[i]) << " to " << std::get<2>(segments[i]) 
                << " and " << std::get<0>(segments[i + 1]) << " to " << std::get<2>(segments[i + 1]);
        } else if (end1 > start2 + tol) {
            mhandler << "Warning: overlap found between segments " << std::get<0>(segments[i]) << " to " << std::get<2>(segments[i])
                << " and " << std::get<0>(segments[i + 1]) << " to " << std::get<2>(segments[i + 1]);
        }
    }
    if (std::get<0>(segments[0]).real() > tol || std::get<2>(segments.back()).real() < 1 - tol) {
        mhandler << "Warning: segments do not cover the whole range from 0 to 1" << std::endl;
    }
}

void Segments::determine_workingpre(std::vector<Interval>& segs) {
    int n_segs = segs.size(), i = 0;
    while (i < n_segs) {
        auto& seg = segs[i];
        Complex start, expansion, end;
        std::tie(start, expansion, end, std::ignore) = seg;

        Real radius, ratio;
        std::vector<Complex> dist(poles_all.size());
        for (int j = 0; j < poles_all.size(); j++) dist[j] = poles_all[j] - expansion;
        radius = abs(*std::min_element(dist.begin(), dist.end(), [](Complex a, Complex b) { return (abs(a) < abs(b)); }));

        Real est = std::max(abs(start - expansion), abs(end - expansion));
        ratio = est > radius ? est / radius : (Real)1;
        int extra_pre = int(log(pow(ratio, xorder)) / log(10));
        
        if (extra_pre / workpre > 5) {
            mhandler << "Warning: segment from " << start << " to " << end << " requires high working precision. " 
                << " Break it into two." << std::endl;
            // break the segment into two
            seg = std::make_tuple(start, (start + expansion) / 2, expansion, workpre);
            segs.insert(segs.begin() + i + 1, std::make_tuple(expansion, (end + expansion) / 2, end, workpre));
            n_segs++;
        } else {
            std::get<3>(seg) = extra_pre + workpre;
            i++;
        }
    }
}

std::vector<Interval> Segments::run(Complex ini, Complex fin) {
    // mapping from ini, fin to 0, 1
    Complex a, b;
    a =  1 / (fin - ini);
    b = - ini / (fin - ini);
    // transform both poles_phy and poles_all into [0, 1] coordinates (fixes upstream precision-inflation bug!)
    for (auto& pole : poles_phy) pole = a * pole + b;
    for (auto& pole : poles_all) pole = a * pole + b;
    // check if any of the poles is in [0, 1]
    for (auto& pole : poles_phy) {
        Real t = pole.real();
        Real d = abs(pole.imag());
        if (d < tol && t > -tol && t < 1 + tol)
        return std::vector<Interval>();
    }
    add_segment(0, 1);
    sort_segments();
    determine_workingpre(segments);
    // map back to original range
    for (auto& segment : segments) {
        std::get<0>(segment) = (std::get<0>(segment) - b) / a;
        std::get<1>(segment) = (std::get<1>(segment) - b) / a;
        std::get<2>(segment) = (std::get<2>(segment) - b) / a;
    }

    return segments;        
}

std::vector<Interval> DiffEq::run_interval(Complex ini, Complex fin, Method method, const std::vector<Complex>& poles_phy) {
    // method All: all poles as physical poles
    // method Input: only input poles as physical poles
    // method Zero: specialize for amflow. only 0 as physical poles
    int segpre = std::min(ratpre, workpre);
    if (method == Method::All) {
        Segments segments(poles, poles, segpre, workpre, order);
        return segments.run(ini, fin);
    } else if (method == Method::Input) {
        Segments segments(poles, poles_phy, segpre, workpre, order);
        return segments.run(ini, fin);
    } else if (method == Method::Zero) {
        // some manual work
        std::vector<Complex> poles_zero = {Complex(0, 0, workpre)};
        Segments segments(poles, poles_zero, segpre, workpre, order);
        std::vector<Interval> res;

        Complex dir = Complex(0, -1, workpre);
        if (ini.imag() > 0) dir = Complex(0, 1, workpre);
        Complex start = dir * abs(ini), end = dir * abs(fin);
        Complex run = start;
        while (!is_zero(run - end, segments.tol)) {
            if (abs(run * 2 / 3) < abs(end) + segments.tol) {
                res.push_back(std::make_tuple(run, (run + end) / 2, end, workpre));
                run = end;
            } else {
                Real next = std::max(abs(run * 1 / 3), abs(end));
                res.push_back(std::make_tuple(run, run * 2 / 3, dir * next, workpre));
                run = dir * next;  
            }
        }

        segments.determine_workingpre(res);
        return res;
    } else {
        throw std::invalid_argument("run_interval: invalid method");
        return {};
    }
}

std::vector<Complex> DiffEq::run_segment(Complex ini, Complex fin) {
    Real chop = compare_chop(std::min(ratpre, workpre));

    Complex dir = fin - ini;
    if (is_zero(dir, chop)) return {ini};
    // skip if find a pole in the segment
    for (auto& value : poles) {
        Complex ratio = (value - ini) / dir;
        Real dist = abs(ratio.imag()) * abs(dir);
        Real t = ratio.real();
        if (dist < chop && t > -chop && t < 1 + chop) {
            // mhandler << "Warning: pole " << value << " found in the segment from " << ini << " to " << fin;
            // mhandler << ", skipping this direction" << std::endl;
            return {};
        }
    }
    
    dir /= abs(dir); // normalize
    std::vector<Complex> run;
    Complex point = ini;
    Real radius;

    std::vector<Complex> dist(poles.size());
    while (true) {        
        run.push_back(point);
        for (int i = 0; i < poles.size(); i++) dist[i] = poles[i] - point;
        radius = abs(*std::min_element(dist.begin(), dist.end(), [](Complex a, Complex b) { return (abs(a) < abs(b)); }));
        if (abs(fin - point) < radius / 2 + chop) break;
        if (run.size() > runleng) {
            mhandler << "Warning: too many steps in run_segment, possible singularity encountered" << std::endl;
            return {};
        }
        point += radius / 2 * dir;
    }
    run.push_back(fin);

    return run;
}

std::vector<Complex> DiffEq::run_eta_dir(Complex dir) {
    dir /= abs(dir); // normalize
    Real chop = compare_chop(std::min(ratpre, workpre));

    Complex fin, ini;
    fin = Complex(0, 0, workpre);
    for (auto& value : poles) {
        if (is_zero(value, chop)) continue;
        else {
            fin = abs(value) / 2 * dir;
            break;
        }
    }

    if (fin != Complex(0, 0, workpre)) ini = 2 * abs(poles.back()) * dir;
    else {
        ini = dir;
        fin = dir;
    }

    return run_segment(ini, fin);
}

static Direction parse_direction(const std::string& dir_str) {
    // default to NegIm
    if (dir_str.empty()) return Direction::NegIm;
    // remove ""
    std::string dir = dir_str;
    if (dir[0] == '"' && dir[dir.size() - 1] == '"') {
        dir = dir.substr(1, dir.size() - 2);
    }
    if (dir == "Re") return Direction::Re;
    else if (dir == "Im") return Direction::Im;
    else if (dir == "NegIm") return Direction::NegIm;
    else if (dir == "NegRe") return Direction::NegRe;
    else {
        throw std::invalid_argument("parse_direction: invalid direction string");
        return Direction::NegIm;
    }
}

std::vector<Complex> DiffEq::run_eta(std::string direction_str) {
    Direction direction = parse_direction(direction_str);

    int candidates = 10; // in fact it's 2 * candidates + 1
    std::vector<Complex> dirs(2 * candidates + 1);
    for (int i = - candidates; i <= candidates; i++) {
        Complex dir(1, i, workpre);
        switch (direction) {
            case Direction::Re:
                break;
            case Direction::Im:
                dir *= Complex(0, 1, workpre);
                break;
            case Direction::NegIm:
                dir *= Complex(0, -1, workpre);
                break;
            case Direction::NegRe:
                dir *= Complex(-1, 0, workpre);
            default:
                break;
        }
        dirs[i + candidates] = dir;
    }

    std::vector<std::vector<Complex>> runs;
    for (auto& dir : dirs) {
        auto run = run_eta_dir(dir);
        runs.push_back(run);
    }

    // find the shortest run
    int min_index = -1;
    if (!runs[candidates].empty()) min_index = candidates;
    for (int i = 0; i < runs.size(); i++) {
        if (runs[i].empty()) continue;
        if (min_index == -1) min_index = i;
        else if (runs[i].size() < runs[min_index].size()) min_index = i;
    }
    if (min_index == -1) {
        throw std::runtime_error("run_eta: no valid run path found");
    }

    return runs[min_index];
}

} // namespace desolver
