#include <set>
#include <random>
#include <fstream>

#include "mpsolver.hpp"
#include "io.hpp"

namespace desolver {

std::shared_ptr<MPSolver> setupDE(const std::vector<std::vector<std::string>>& diffeq_s,
    const std::unordered_map<std::string, Rational>& numeric, const std::string& var, int wkpre, int xorder) {
    bool complex_mode = complex_diffeq(diffeq_s);

    if (complex_mode) {
        std::unordered_map<std::string, ComRat> numeric_c;
        for (auto& [key, val] : numeric) {
            numeric_c[key] = ComRat(val);
        }
        return std::make_shared<MPSolver>(diffeq_s, numeric_c, var, wkpre, xorder);
    }

    return std::make_shared<MPSolver>(diffeq_s, numeric, var, wkpre, xorder);
}

void MPSolver::init() {
    // initialize dx, ax, bn, bd with correct sizes
    dx.resize(blocks.size());
    ax.resize(blocks.size());
    bn.resize(blocks.size());
    bd.resize(blocks.size());
    for (size_t i = 0; i < blocks.size(); i++) {
        int blen = blocks[i].size();
        ax[i].resize(blen, std::vector<Poly>(blen, Poly()));
        bn[i].resize(blen, std::vector<Poly>(subids[i].size(), Poly()));
        bd[i].resize(blen, std::vector<Poly>(subids[i].size(), Poly()));
    }
}

void MPSolver::print_dx(std::ostream& os) {
    for (int i = 0; i < dx.size(); i++) {
        os << "dx[" << i << "] = " << dx[i] << std::endl;
    }
    os << std::endl;
    return ;
}

void MPSolver::print_ax(std::ostream& os) {
    for (int i = 0; i < ax.size(); i++) {
        os << "ax[" << i << "]:" << std::endl;
        for (int j = 0; j < ax[i].size(); j++) {
            for (int k = 0; k < ax[i][j].size(); k++) {
                os << ax[i][j][k] << " ";
                if (k != ax[i][j].size() - 1) os << "\t";
            }
            if (j != ax[i].size() - 1) os << std::endl;
        }
        os << std::endl;
    }
    os << std::endl;
    return ;
}

void MPSolver::print_bn(std::ostream& os) {
    for (int i = 0; i < bn.size(); i++) {
        os << "bn[" << i << "]:" << std::endl;
        for (int j = 0; j < bn[i].size(); j++) {
            for (int k = 0; k < bn[i][j].size(); k++) {
                os << bn[i][j][k] << " ";
                if (k != bn[i][j].size() - 1) os << "\t";
            }
            if (j != bn[i].size() - 1) os << std::endl;
        }
        os << std::endl;
    }
    os << std::endl;
    return ;
}

void MPSolver::print_bd(std::ostream& os) {
    for (int i = 0; i < bd.size(); i++) {
        os << "bd[" << i << "]:" << std::endl;
        for (int j = 0; j < bd[i].size(); j++) {
            for (int k = 0; k < bd[i][j].size(); k++) {
                os << bd[i][j][k] << " ";
                if (k != bd[i][j].size() - 1) os << "\t";
            }
            if (j != bd[i].size() - 1) os << std::endl;
        }
        os << std::endl;
    }
    os << std::endl;
    return ;
}

void MPSolver::print_exponent(std::ostream& os) {
    for (int i = 0; i < exponent.size(); i++) {
        os << "exponent[" << i << "]:" << std::endl;
        for (int j = 0; j < exponent[i].size(); j++) {
            for (int k = 0; k < exponent[i][j].size(); k++) {
                os << exponent[i][j][k] << " ";
            }
            os << std::endl;
        }
        os << std::endl;
    }
    os << std::endl;
    return ;
}

void MPSolver::matrix_translation(Complex x1) {
    infinity_exact_orders = false;
    // cast rational ax0, bn0, bd0, dx0 to complex ax, bn, bd, dx
    std::visit([this](const auto& Elem) {
        for (size_t i = 0; i < blocks.size(); i++) {
            to_complex(Elem.dx0[i], dx[i], workpre);
            for (size_t j = 0; j < blocks[i].size(); j++) {
                for (size_t k = 0; k < blocks[i].size(); k++) {
                    to_complex(Elem.ax0[i][j][k], ax[i][j][k], workpre);
                }
                for (size_t k = 0; k < subids[i].size(); k++) {
                    to_complex(Elem.bn0[i][j][k], bn[i][j][k], workpre);
                    to_complex(Elem.bd0[i][j][k], bd[i][j][k], workpre);
                }
            }
        }
    }, storage);

    // for each block in blocks, shift dx, ax, bn, bd by x1
    for (size_t i = 0; i < blocks.size(); i++) {
        poly_shift(dx[i], x1);
        for (size_t j = 0; j < blocks[i].size(); j++) {
            for (size_t k = 0; k < blocks[i].size(); k++) {
                poly_shift(ax[i][j][k], x1);
            }
            for (size_t k = 0; k < subids[i].size(); k++) {
                poly_shift(bn[i][j][k], x1);
                poly_shift(bd[i][j][k], x1);
            }
        }
    }
    
    return ;
}

// deinf = -eta^-2 (de/.eta->1/eta). eta^-2 affects ax, bn
void MPSolver::matrix_inverse() {
infinity_exact_orders = true;
    infinity_dx_orders.resize(blocks.size());
    infinity_bd_orders.resize(blocks.size());
std::visit([this](const auto& Elem) {
    auto scaled = [this](const auto& value, const auto& divisor) {
        auto exact = value;
        exact = exact / divisor;
        return to_complex(exact, workpre);
    };
    auto reversed_order = [](const auto& poly) {
        for (int j = int(poly.size()) - 1; j >= 0; --j)
            if (poly[j] != 0) return int(poly.size()) - 1 - j;
        return -1;
    };
    // loop though blocks
    for (size_t i = 0; i < blocks.size(); i++) {
        int diff, len;
        int maxd = int(Elem.dx0[i].size()) - 1;
        const int dxorder = reversed_order(Elem.dx0[i]);
        if (dxorder < 0) throw std::runtime_error("zero infinity diagonal denominator");
        auto dxnorm = Elem.dx0[i][maxd-dxorder];
        dxnorm = -dxnorm; // matrix_inverse places the derivative minus sign in dx
        infinity_bd_orders[i].resize(blocks[i].size());
        // analogously find maxa
        int maxa = 0;
        for (size_t j = 0; j < blocks[i].size(); j++) {
            for (size_t k = 0; k < blocks[i].size(); k++) {
                len = Elem.ax0[i][j][k].size();
                if (len - 1 > maxa) maxa = len - 1;
            }
        }
        // if lr is true, eta^(maxd - 2 - maxa) is multiplied to ax, otherwise eta^(maxa - maxd + 2) is multiplied to dx
        bool lr = maxd - 2 - maxa > 0;

        // pad zeros to ax and reverse
        for (size_t j = 0; j < blocks[i].size(); j++) {
            for (size_t k = 0; k < blocks[i].size(); k++) {
                len = int(Elem.ax0[i][j][k].size()) - 1;
                diff = lr ? maxd - 2 - len: maxa - len;
                ax[i][j][k].resize(len + 1 + diff);
                for (int l = 0; l < diff; l++) ax[i][j][k][l] = Complex(0, 0, workpre);
                for (int l = 0; l < len + 1; l++) {
                    ax[i][j][k][l + diff] = scaled(Elem.ax0[i][j][k][len - l], dxnorm);
                }
            }
        }

        diff = lr ? 0 : maxa - maxd + 2;
        infinity_dx_orders[i] = diff + dxorder;
        dx[i].resize(maxd + 1 + diff);
        for (int j = 0; j < diff; j++) dx[i][j] = Complex(0, 0, workpre);
        for (int j = 0; j < maxd + 1; j++) {
            dx[i][j + diff] = scaled(Elem.dx0[i][maxd - j], dxnorm);
        }

        Complex neg(-1, 0, workpre);
        poly_times(dx[i], neg);

        // invert bn and bd
        int maxbn, maxbd;
        for (size_t j = 0; j < blocks[i].size(); j++) {
            infinity_bd_orders[i][j].resize(subids[i].size());
            for (size_t k = 0; k < subids[i].size(); k++) {
                int diffn = 0, diffd = 0;
                maxbn = int(Elem.bn0[i][j][k].size()) - 1;
                maxbd = int(Elem.bd0[i][j][k].size()) - 1;
                if (lr) {
                    diff = maxd - 2 - maxbn + maxbd;
                    if (diff > 0) diffn = diff;
                    else diffd = -diff;
                } else {
                    diff = maxa - maxbn + maxbd;
                    if (diff > 0) diffn = diff;
                    else diffd = -diff;
                }
                const int bdorder = reversed_order(Elem.bd0[i][j][k]);
                if (bdorder < 0) throw std::runtime_error("zero infinity offdiagonal denominator");
                auto bdnorm = Elem.bd0[i][j][k][maxbd-bdorder];
                auto bnnorm = dxnorm;
                bnnorm = bnnorm * bdnorm;
                infinity_bd_orders[i][j][k] = diffd + bdorder;
                bn[i][j][k].resize(maxbn + 1 + diffn);
                bd[i][j][k].resize(maxbd + 1 + diffd);
                for (int l = 0; l < diffn; l++) bn[i][j][k][l] = Complex(0, 0, workpre);
                for (int l = 0; l < diffd; l++) bd[i][j][k][l] = Complex(0, 0, workpre);
                for (int l = 0; l < maxbn + 1; l++) {
                    bn[i][j][k][l + diffn] = scaled(Elem.bn0[i][j][k][maxbn - l], bnnorm);
                }
                for (int l = 0; l < maxbd + 1; l++) {
                    bd[i][j][k][l + diffd] = scaled(Elem.bd0[i][j][k][maxbd - l], bdnorm);
                }
            }
        }
    }
}, storage);
    return ;
}

void MPSolver::matrix_rescale(bool on) {
    scale.resize(blocks.size());
    Real chop = sparse_chop(workpre);

    if (!on) {
        for (size_t i = 0; i < blocks.size(); i++) {
            int max_order = std::max((int)dx[i].size(), order + 2 * exorder + 2);
            scale[i].resize(max_order);
            scale[i][0] = Complex(1, 0, workpre);
            for (int j = 1; j < max_order; j++) {
                scale[i][j] = scale[i][j - 1];
            }
        }
        return ;
    }

    for (size_t i = 0; i < blocks.size(); i++) {
        int max_order = std::max((int)dx[i].size(), order + 2 * exorder + 2);
        // find a scale for block i
        Complex max_scale_i(1, 0, workpre);
        Complex min_scale_i(1, 0, workpre);
        int posi = first_nonzero(dx[i], chop);
        if (posi == -1) {
            throw std::runtime_error("Error: zero dx, cannot determine scale for rescaling.");
        }
        Real norm = abs(dx[i][posi]);
        for (size_t j = 0; j < blocks[i].size(); j++) {
            for (size_t k = 0; k < blocks[i].size(); k++) {
                max_order = std::max(max_order, (int)ax[i][j][k].size());
                for (size_t l = 0; l < ax[i][j][k].size(); l++) {
                    if (l == 0) continue;
                    Real compare = pow(abs(ax[i][j][k][l]) / norm, 1 / l);
                    if (compare > abs(max_scale_i)) {
                        max_scale_i = compare;
                    }
                    if (compare < abs(min_scale_i)) {
                        min_scale_i = compare;
                    }
                }
            }
        }
        // generate scale powers
        // Note: reasonable scaling?
        Complex lambda = 1 / sqrt(min_scale_i * max_scale_i);
        scale[i].resize(max_order);
        scale[i][0] = Complex(1, 0, workpre);
        for (int j = 1; j < max_order; j++) {
            scale[i][j] = scale[i][j - 1] * lambda;
        }
        // rescale dx, ax
        for (size_t j = 0; j < dx[i].size(); j++) {
            if (j == 0) {
                dx[i][j] /= scale[i][1];
                continue;
            }
            dx[i][j] *= scale[i][j - 1];
        }
        for (size_t j = 0; j < blocks[i].size(); j++) {
            for (size_t k = 0; k < blocks[i].size(); k++) {
                for (size_t l = 0; l < ax[i][j][k].size(); l++) {
                    ax[i][j][k][l] *= scale[i][l];
                }
            }
        }
    }
    return ;    
}

////////////////////// FOR REGULAR POINTS ////////////////////////

std::vector<Poly> MPSolver::map_rational_expansion(int index, std::vector<Poly>& exps) {
    // create a vector of Polys of size blocks[index].size() and initialize each element to a Poly of size exps[0].size() with Complex(0, 0, workpre)
    std::vector<Poly> nh(blocks[index].size(), Poly(exps[0].size(), Complex(0, 0, workpre)));

    // create a vector of Polys of size subids[index].size()
    std::vector<Poly> term(subids[index].size());
    // loop through each element in blocks[index]
    for (size_t i = 0; i < blocks[index].size(); i++) {
        // if sub_blocks[index].size() is 0, continue to the next iteration
        if (sub_blocks[index].size() == 0) continue;
        for (size_t j = 0; j < subids[index].size(); j++) {
            term[j] = rational_expansion(bn[index][i][j], bd[index][i][j], exps[subids[index][j]]);
        }

        // sums up term to form nh[i]
        for (size_t j = 0; j < term.size(); j++) {
            for (size_t n = 0; n < exps[0].size(); n++) nh[i][n] += term[j][n];
        }
    }
    return nh;
}

void MPSolver::regular_expansion(Complex x1, std::vector<Complex>& bc, RegSer& res) {
    ScopedTimer timer("regular_expansion", 2);
    matrix_translation(x1);

    res.point = x1;
    std::vector<Poly>& exps = res.regser;
    exps.resize(bc.size());
    for (int i = 0; i < bc.size(); i++) {
        exps[i].resize(order + 1);
        exps[i][0] = bc[i];
        for (int j = 1; j <= order; j++) exps[i][j] = Complex(0, 0, workpre);
    }
    
    // loop through the blocks
    for (int i = 0; i < blocks.size(); i++) {
        std::vector<Poly> nh = map_rational_expansion(i, exps);
    
        for (int n = 1; n <= order; n++) {
            // calculate nth order coefficients by matching n-1th order in eta
            for (int j = 0; j < blocks[i].size(); j++) {
                exps[blocks[i][j]][n] = nh[j][n - 1];
                for (int dd = 1; dd < dx[i].size(); dd++) {
                    if (n - dd <= 0) break;
                    exps[blocks[i][j]][n] -= Complex(n - dd, 0, workpre) * dx[i][dd] * exps[blocks[i][j]][n - dd];
                }
                for (int k = 0; k < blocks[i].size(); k++) {
                    for (int aa = 0; aa < ax[i][j][k].size(); aa++) {
                        if (n - aa - 1 < 0) break;
                        exps[blocks[i][j]][n] += ax[i][j][k][aa] * exps[blocks[i][k]][n - aa - 1];
                    }
                }
                exps[blocks[i][j]][n] /= Complex(n, 0, workpre) * dx[i][0];
            }
        }
    }
    return ;
}

// perform expansion at a regular point x1 with boundary condition bc at x2 (similar to singular expansion approach)
void MPSolver::regular_expansion(Complex x1, Complex x2, std::vector<Complex>& bc, RegSer& res) {
    ScopedTimer timer("regular_matching", 2);
    matrix_translation(x1);

    res.point = x1;
    std::vector<Poly>& exps = res.regser;
    exps.resize(bc.size());
    // initialize all coefficients to zero
    for (int i = 0; i < bc.size(); i++) {
        exps[i].resize(order + 1);
        for (int j = 0; j <= order; j++) {
            exps[i][j] = Complex(0, 0, workpre);
        }
    }

    // initialize bb and kk vectors
    std::vector<Complex> bb;
    std::vector<std::vector<Complex>> kk;

    // loop through the blocks
    for (int i = 0; i < blocks.size(); i++) {
        std::vector<Poly> nh = map_rational_expansion(i, exps);

        int blen = blocks[i].size();
        int len = blen * (order + 1);

        bb.resize(len);
        kk.resize(len);
        for (int j = 0; j < len; j++) kk[j].resize(blen);
        // initialize kk[0] with identity matrix, bb[0] with zero
        for (int j = 0; j < blen; j++) {
            bb[j] = Complex(0, 0, workpre);
            kk[j][j] = Complex(1, 0, workpre);
        }
            
        // calculate nth order coefficients by matching n-1th order in eta
        for (int n = 1; n <= order; n++) {
            // add nh to bb, initialize kk with 0
            for (int j = 0; j < blen; j++) {
                bb[j + n * blen] = nh[j][n - 1];
                for (int k = 0; k < blen; k++) kk[j + n * blen][k] = Complex(0, 0, workpre);
            }

            // times dx and ax
            for (int j = 0; j < blen; j++) {
                for (int dd = 1; dd < dx[i].size(); dd++) {
                    if (n - dd <= 0) break;
                    bb[j + n * blen] -= Complex(n - dd, 0, workpre) * dx[i][dd] * bb[j + (n - dd) * blen];
                    for (int k = 0; k < blen; k++) {
                        kk[j + n * blen][k] -= Complex(n - dd, 0, workpre) * dx[i][dd] * kk[j + (n - dd) * blen][k];
                    }
                }
                for (int k = 0; k < blen; k++) {
                    for (int aa = 0; aa < ax[i][j][k].size(); aa++) {
                        if (n - aa - 1 < 0) break;
                        bb[j + n * blen] += ax[i][j][k][aa] * bb[k + (n - aa - 1) * blen];
                        for (int l = 0; l < blen; l++) {
                            kk[j + n * blen][l] += ax[i][j][k][aa] * kk[k + (n - aa - 1) * blen][l];
                        }
                    }
                }
            }

            // normalize
            for (int j = 0; j < blen; j++) {
                bb[j + n * blen] /= Complex(n, 0, workpre) * dx[i][0];
                for (int k = 0; k < blen; k++) {
                    kk[j + n * blen][k] /= Complex(n, 0, workpre) * dx[i][0];
                }
            }
        }

        // matching
        Complex mu = Complex(0, 0, workpre);
        std::vector<std::vector<Complex>> finalmat = kksum(x1, x2, mu, blen, 0, order, kk);
        std::vector<Complex> finalvec = bbsum(x1, x2, mu, blen, 0, order, bb);
        for (int j = 0; j < blen; j++) {
            // insert boundary condition
            finalvec[j] = - finalvec[j] + bc[blocks[i][j]];
            // construct the augmented matrix with finalmat and finalvec
            finalmat[j].push_back(finalvec[j]);
        }

        // solve the linear system
        std::vector<Complex> solution;
        row_reduce(finalmat);
        int err = solve_matrix(finalmat, solution, compare_chop(workpre));
        if (err == 1) {
            throw std::runtime_error("regular_expansion: Inconsistent system of equations. "
                "Differential equation and boundary condition not consistent.");
        } else if (err == 2) {
            throw std::runtime_error("regular_expansion: The system of equations has infinite solutions. Not handled yet.");
        }
        
        // fill in the final solution
        for (int k = 0; k < blen; k++) {
            for (int n = 0; n <= order; n++) {
                exps[blocks[i][k]][n] = bb[k + n * blen];
                for (int l = 0; l < blen; l++) {
                    exps[blocks[i][k]][n] += kk[k + n * blen][l] * solution[l];
                }
            }
        }
    }
    return;
}

void MPSolver::regular_run(std::vector<Complex>& run, std::vector<Complex>& bc) {
    ScopedTimer timer("regular_run", 1);
    RegSer res;
    for (int i = 0; i < run.size() - 1; i++) {
        mhandler << "Running from " << run[i] << " to " << run[i + 1] << "..." << std::endl;
        regular_expansion(run[i], bc, res);
        res.sum(run[i + 1], bc);
    }
    return ;
}

// assumes previous end is next start
void MPSolver::regular_run(std::vector<std::tuple<Complex, Complex, Complex, int>>& segments, std::vector<Complex>& bc) {
    ScopedTimer timer("matching_run", 1);
    RegSer res;
    int original_workpre = workpre;
    for (int i = 0; i < segments.size(); i++) {
        Complex start, expansion, end;
        int workprecision;
        std::tie(start, expansion, end, workprecision) = segments[i];
        workpre = workprecision;
        set_precision(workpre);

        mhandler << "Running from " << start << " to " << end << " by expansion at " << expansion; 
        mhandler << " with working precision " << workprecision << "..." << std::endl;
        
        regular_expansion(expansion, start, bc, res);
        res.sum(end, bc);
    }
    workpre = original_workpre;
    set_precision(workpre);
    return ;
}

////////////////////// FOR SINGULAR POINTS ////////////////////////

// find_pow_log function that works with Complex numbers
std::vector<std::vector<Region>> MPSolver::find_pow_log(int index, std::string x1_s) {
    ScopedTimer timer("find_pow_log", 2);
    struct RestorePrecision {
        int precision;
        ~RestorePrecision() { set_precision(precision); }
    } restore{workpre};

    std::vector<std::vector<Region>> res;
    res.reserve(blocks[index].size());
    int precision = std::max(450, std::max(workpre / 2, ratpre * 9 / 2));
    if (try_pow_log(index, x1_s, precision, res)) return res;

    // Only retry exhausted order searches. Rebuild from exact coefficients,
    // keeping completed integrals and discarding the failed elimination.
    for (int next : {720, 1080}) {
        if (next <= precision) continue;
        mhandler << "find_pow_log: retrying block " << index << " from integral "
                 << blocks[index][res.size()] << " at precision " << next << std::endl;
        precision = next;
        if (try_pow_log(index, x1_s, precision, res)) return res;
    }

    std::string warning = "find_pow_log: No solution found for integral " + std::to_string(blocks[index][res.size()]);
    warning += " in block " + std::to_string(index) + " at precision " + std::to_string(precision);
    throw std::runtime_error(warning + ". Try increasing rationalize precision.");
}

bool MPSolver::try_pow_log(int index, const std::string& x1_s, int fpl_wkpre,
                           std::vector<std::vector<Region>>& res) {
    int len = blocks[index].size();
    int fpl_min_order = 10;
    int fpl_max_order = std::max(4 * len, fpl_min_order);
    int fpl_order = std::max(len * 3 / 2, fpl_min_order);
    int fpl_incr_order = std::max(len / 2, 2);
    PolyLt::choporder = fpl_min_order;

    int internal_ratpre = fpl_wkpre / 2;
    // this choice is able to reconstruct indicial equations with rational denominator
    // no larger then 10^(internal_ratpre * 9 / 20) ~ 10^100
    set_precision(fpl_wkpre);
    PolyLt::set_workpre(fpl_wkpre);

    Complex x1;
    bool infinite = false;
    if (x1_s == "inf" || x1_s == "infinity" || x1_s == "Inf" || x1_s == "Infinity") {
        infinite = true;
        x1 = Complex(0, 0, fpl_wkpre);
    } else {
        x1 = parse_point(x1_s, fpl_wkpre);
    }
    
    std::vector<std::vector<PolyLt>> numMatrix(len);
    std::vector<std::vector<PolyLt>> denMatrix(len);

    int diff, size;
    int maxd = 0, maxa = 0;
    std::visit([&](const auto& Elem) {
        maxd = int(Elem.dx0[index].size()) - 1;
        for (int j = 0; j < len; j++) {
            for (int k = 0; k < len; k++) {
                size = Elem.ax0[index][j][k].size();
                if (size - 1 > maxa) maxa = size - 1;
            }
        }
    }, storage);
    bool lr = maxd - 2 - maxa > 0;

    for (int i = 0; i < len; i++) {
        numMatrix[i].resize(len);
        denMatrix[i].resize(len);
        for (int j = 0; j < len; j++) {
            Poly axcopy, dxcopy;
            std::visit([&](const auto& Elem) {
            if (infinite) {
                size = int(Elem.ax0[index][i][j].size()) - 1;
                diff = lr ? maxd - 2 - size: maxa - size;
                axcopy.resize(size + 1 + diff);
                for (int l = 0; l < diff; l++) axcopy[l] = 0;
                for (int l = 0; l < size + 1; l++) {
                    axcopy[l + diff] = to_complex(Elem.ax0[index][i][j][size - l], fpl_wkpre);
                }

                diff = lr ? 0 : maxa - maxd + 2;
                dxcopy.resize(maxd + 1 + diff);
                for (int l = 0; l < diff; l++) dxcopy[l] = 0;
                for (int l = 0; l < maxd + 1; l++) {
                    dxcopy[l + diff] = to_complex(Elem.dx0[index][maxd - l], fpl_wkpre);
                }
                poly_times(dxcopy, Complex(-1, 0, fpl_wkpre));
            } else {
                to_complex(Elem.ax0[index][i][j], axcopy, fpl_wkpre);
                to_complex(Elem.dx0[index], dxcopy, fpl_wkpre);
                poly_shift(axcopy, x1);
                poly_shift(dxcopy, x1);
            }
            }, storage);
            numMatrix[i][j] = PolyLt(0, axcopy);
            denMatrix[i][j] = PolyLt(0, dxcopy);
        }
    }

    // look up table for solutions of indicial equations
    std::vector<std::pair<PolyRat, std::vector<Region>>> eqs_sol; 
    for (int i = static_cast<int>(res.size()); i < len; i++) {
        bool flag = false;
        std::vector<Region> behavior; // behavior of an integral in the block

        while (flag == false && fpl_order <= fpl_max_order) {
            Mat<PolyLt> Mtilde;
            std::vector<PolyLt> row;
            
            // Initialize with constant PolyLt
            for (int j = 0; j < len; j++) {
                if (j == i) row.push_back(PolyLt(Complex(1), fpl_order));
                else row.push_back(PolyLt(Complex(0), fpl_order));
            }
            Mtilde.push_back(row);
            // operation order matters below, since we use length of lhs in PolyLt arithmetics

        {
            ScopedTimer timer_inner("construct_Mtilde", 3);
            for (int j = 0; j < len; j++) {
                std::vector<PolyLt> rowd(len);
                for (int k = 0; k < len; k++) {
                    rowd[k] = Mtilde.back()[k].derivative();
                    for (int l = 0; l < len; l++) rowd[k] += (Mtilde.back()[l] * numMatrix[l][k]) / denMatrix[l][k];
                }
                Mtilde.push_back(rowd);
            }
        }

            bool success = behavior_from_matrix(eqs_sol, behavior, Mtilde, internal_ratpre);

            if (success == false) {
                fpl_order += fpl_incr_order;
                continue;
            }
            flag = true;
        }

        if (!flag) return false;
        res.push_back(behavior);
    }
    return true;
}

std::vector<std::vector<Region>> MPSolver::find_behavior(std::string x1_s) {
    Real schop = sparse_chop(workpre);

    // add dexp to exponent
    std::vector<int> dexp(blocks.size());
    exponent.resize(blocks.size());
    for (int i = 0; i < blocks.size(); i++) {
        exponent[i].resize(blocks[i].size());
        dexp[i] = infinity_exact_orders ? infinity_dx_orders[i] : first_nonzero(dx[i], schop);
        for (int j = 0; j < blocks[i].size(); j++) {
            exponent[i][j].resize(subids[i].size());
            for (int k = 0; k < subids[i].size(); k++) exponent[i][j][k] = dexp[i] + (infinity_exact_orders ? infinity_bd_orders[i][j][k] : first_nonzero(bd[i][j][k], schop));
        }
    }

    std::vector<std::vector<Region>> block_beh(blocks.size());
    for (int i = 0; i < blocks.size(); i++) {
        std::vector<std::vector<Region>> essential_beh = find_pow_log(i, x1_s);
        std::vector<std::vector<Region>> merged_beh;

        // merge the behaviors of the sub blocks, consider integrals separately
        for (int j = 0; j < blocks[i].size(); j++) {
            // find the maximal in exponent[i][j]
            int max = 0;
            if (exponent[i][j].size() != 0) max = *max_element(exponent[i][j].begin(), exponent[i][j].end()) - 1;
            if (max < 0) max = 0;

            std::vector<std::vector<Region>> sub_beh(sub_blocks[i].size());
            for (int k = 0; k < sub_blocks[i].size(); k++) {
                sub_beh[k] = block_beh[sub_blocks[i][k]];
                // subtract max in every element in sub_beh[k].first
                if (max != 0) {
                    for (int l = 0; l < sub_beh[k].size(); l++) sub_beh[k][l].first -= max;
                }
            }
            std::vector<Region> sub = merge_behavior(sub_beh, false);

            // put essential behavior in the front because sub could be empty
            merged_beh.push_back(merge_behavior({essential_beh[j], sub}, true));
        }
        // merge the behaviors in the blocks[i]
        block_beh[i] = merge_behavior(merged_beh, false, false);
    }

    // convert block-wise behaviors to integral-wise behaviors
    std::vector<std::vector<Region>> res(bool_matrix.size());
    for (int i = 0; i < blocks.size(); i++) {
        for (int j = 0; j < blocks[i].size(); j++) {
            res[blocks[i][j]] = block_beh[i];
        }
    }
    return res;
}

// equation order: increasing in order, decreasing in logk
// first eliminate variables in reverse order, then substitute variables in order
std::vector<Eq> MPSolver::gen_homo_eqs(int index, const std::pair<Complex, int>& beh, int totalorder) {
    Real schop = sparse_chop(workpre);

    int blen = blocks[index].size();
    int logk = beh.second;
    int olen = blen * (1 + logk);
    int len = olen * (totalorder + 2);
    std::vector<Eq> res(len);

    // construct the homogeneous equations
    // generate Eqs from -1 to totalorder, size = totalorder + 2, in accordance with nh
    int i = 0, n = 0, b = 0, k = 0;
    while (i < len) {
        // res[i] is about equation at order n - 1, logk - k, bth integral in the block
        // res[i][i] is the main term: at order n, logk - k, bth integral in the block
        for (int j = 0; j < dx[index].size(); j++) {
            if (n - j < 0) break; 
            res[i][i - olen * j].precision(workpre);
            res[i][i - olen * j] += (n - j + beh.first) * dx[index][j];
            // logs are in reverse order
            if (k != 0) {
                res[i][i - olen * j].precision(workpre);
                res[i][i - olen * j - blen] += Complex(1 + logk - k, 0, workpre) * dx[index][j];
            }
        }
        for (int l = 0; l < blen; l++) {
            for (int j = 0; j < ax[index][b][l].size(); j++) {
                if (n - j - 1 < 0) break;
                res[i][i - olen * (j + 1)].precision(workpre);
                res[i][i - olen * (j + 1) + l - b] -= ax[index][b][l][j];
            }
        }

        // loop through the map res[i] to drop elements with zero value
        for (auto it = res[i].begin(); it != res[i].end();) {
            if (abs(it->second) < schop) {
                it = res[i].erase(it);
            } else {
                it++;
            }
        }

        i++;
        n = i / olen;
        b = i % blen;
        k = (i % olen) / blen;
    }

    return res;
}

static std::string block_integrals(const std::vector<int>& blocks) {
    std::string res = "{";
    for (int i = 0; i < blocks.size(); i++) {
        res += std::to_string(blocks[i] + 1);
        if (i != blocks.size() - 1) res += ",";
    }
    res += "}";
    return res;
}

static std::string region_string(const Region& reg) {
    std::string res = "{";
    res += reg.first.str();
    res += ",";
    res += std::to_string(reg.second);
    res += "}";
    return res;
}

// return true if all are zero, and false otherwise
static bool zero_test(size_t len, const Poly& exp, const std::vector<Real>& abs_powers, const Real& coe, const Real& dchop) {
    // check if all times coe * abs(x2 - x1)^order are smaller than dchop, if not, return false
    for (size_t i = 0; i < len; i++) {
        if (abs(exp[i]) * coe * abs_powers[i] > dchop) {
            return false;
        }
    }
    return true;
}

// return true if abs(exp2/exp1) is smaller than 0.1, and false otherwise
static bool ratio_test(size_t len, const Poly& exp1, const Poly& exp2, const Real& chop) {
    // check if each term abs(exp2/exp1) is smaller than 0.1
    for (size_t i = 0; i < len; i++) {
        if (is_zero(exp1[i], chop)) {
            if (!is_zero(exp2[i], chop)) return false;
        } else {
            if (abs(exp2[i] / exp1[i]) > 0.1) return false;
        }
    }
    return true;
}

void MPSolver::singular_expansion(std::string x1_s, Complex x2_, std::vector<Complex>& bc, AsySer& res) {
    ScopedTimer timer("singular_matching", 1);
    Complex x1, x2;
    if (x1_s == "infinity" || x1_s == "inf" || x1_s == "Infinity" || x1_s == "Inf") {
        x1 = Complex(0, 0, workpre);
        matrix_inverse();
        x2 = 1 / x2_;
    } else {
        x1 = parse_point(x1_s, workpre);
        matrix_translation(x1);
        x2 = x2_;
    }
    // matrix_rescale();
    
    // filter = false;
    // use local exorder for now
    int exordersave = exorder;
    exorder = std::max(exorder - 10, 20);

    Real chop = compare_chop(workpre);
    Real schop = sparse_chop(workpre);

    // Use the matching branch. A zero of Log at one point cannot
    // establish that a log coefficient vanishes in the whole series.
    const Real log_abs = abs(mylog(x2 - x1, prescription));
    const Real log_weight = std::max(Real(1, workpre), log_abs);

    res.point = x1;
    std::vector<std::vector<Region>> block_beh(blocks.size());
    std::vector<std::vector<Region>>& behs = res.behaviors;
    behs.resize(bc.size());
     // structure: bc.size(), beh[i].size(), 1 + logk, order + 1
    std::vector<std::vector<Mat<Complex>>>& exps = res.asyser;
    exps.resize(bc.size());

    // add dexp to exponent
    std::vector<int> dexp(blocks.size());
    exponent.resize(blocks.size());
    for (int i = 0; i < blocks.size(); i++) {
        exponent[i].resize(blocks[i].size());
        dexp[i] = infinity_exact_orders ? infinity_dx_orders[i] : first_nonzero(dx[i], schop);
        for (int j = 0; j < blocks[i].size(); j++) {
            exponent[i][j].resize(subids[i].size());
            for (int k = 0; k < subids[i].size(); k++) exponent[i][j][k] = dexp[i] + (infinity_exact_orders ? infinity_bd_orders[i][j][k] : first_nonzero(bd[i][j][k], schop));
        }
    }

    // loop through the blocks
    for (int i = 0; i < blocks.size(); i++) {
        ScopedTimer timer_block("block " + std::to_string(i), 2);
        std::vector<std::vector<Region>> essential_beh = find_pow_log(i, x1_s);

        std::vector<std::vector<Region>> merged_beh;
        // merge the behaviors of the sub blocks, consider integrals separately
        for (int j = 0; j < blocks[i].size(); j++) {
            // find the maximal in exponent[i][j]
            int max = 0;
            if (exponent[i][j].size() != 0) max = *max_element(exponent[i][j].begin(), exponent[i][j].end()) - 1;
            if (max < 0) max = 0;

            std::vector<std::vector<Region>> sub_beh(sub_blocks[i].size());
            for (int k = 0; k < sub_blocks[i].size(); k++) {
                sub_beh[k] = block_beh[sub_blocks[i][k]];
                // subtract max in every element in sub_beh[k].first
                if (max != 0) {
                    for (int l = 0; l < sub_beh[k].size(); l++) sub_beh[k][l].first -= max;
                }
            }
            std::vector<Region> sub = merge_behavior(sub_beh, false);

            // put essential behavior in the front because sub could be empty
            merged_beh.push_back(merge_behavior({essential_beh[j], sub}, true));
        }
        // merge the behaviors in the blocks[i]
        // Note: always disable behavior filter for now
        block_beh[i] = merge_behavior(merged_beh, false, false);
        // integral-wise behaviors
        for (int j = 0; j < blocks[i].size(); j++) behs[blocks[i][j]] = block_beh[i];

        // try filter behaviors with lower order
        int blen = blocks[i].size();
        int totalorder, rlen;
        int tryorder1 = exorder, tryorder2 = exorder * 3 / 2;

        std::vector<int> variablessave;
        std::vector<std::vector<Complex>> bbsave;
        std::vector<std::vector<std::vector<Complex>>> kksave;
        std::vector<std::vector<Mat<Complex>>> try_exps;

        // calculate abs(x2 - x1)^order for comparison in sum
        Real abs_dist = abs(x2 - x1);
        std::vector<Real> abs_powers(tryorder2 + 1);
        abs_powers[0] = Real(1, workpre);
        for (int i = 0; i < tryorder2; i++) abs_powers[i + 1] = abs_powers[i] * abs_dist;
        Real dchop = pow(Real(2), - order);

        for (size_t t = 0; t < 3; t++) {
            if (!filter || order <= tryorder2) t = 2;

            // first time, tryorder2, second time, chop to obtain tryorder1 automatically, third time, full order
            if (t == 0) {
                totalorder = tryorder2 + exorder;
            } else if (t == 1) {
                totalorder = tryorder1 + exorder;
            } else if (t == 2) {
                totalorder = order + exorder;
            }

            // mhandler << "Trying order " << totalorder << " for block " << i << " with integrals {";
            // for (int j = 0; j < blocks[i].size(); j++) {
            //     mhandler << blocks[i][j];
            //     if (j != blocks[i].size() - 1) mhandler << ", ";
            // }
            // mhandler << "}" << std::endl;

            rlen = block_beh[i].size();
            // structure: rlen, len
            std::vector<std::vector<Complex>> bb(rlen);
            // structure: rlen, len, basis
            std::vector<std::vector<std::vector<Complex>>> kk(rlen);

            std::vector<Complex> finalvec(blen, Complex(0, 0, workpre));
            std::vector<std::vector<Complex>> finalmat(blen);
            // store the length of the basis for each behavior
            std::vector<int> variables;
            int ulen;

            // use saved bb, kk and ulen from t==0
            if (t == 1) {
                bb = bbsave;
                kk = kksave;
                variables = variablessave;
            }

            // loop through the behaviors of the blocks
            for (int j = 0; j < rlen; j++) {
                Complex mu = block_beh[i][j].first;
                int logk = block_beh[i][j].second;
                int olen = blen * (1 + logk);
                int len = olen * (totalorder + 2);
                // mhandler << "Behavior " << j << ": mu = " << mu << ", logk = " << logk << std::endl;

                if (t == 0 || t == 2) {
                    // stp in the original code seems to be positive definite, so puzzling
                    // instead, a new way to construct non-homogeneous terms of this behavior from sub_blocks
                    std::vector<Complex> nh(len, Complex(0, 0, workpre));
                    for (int k = 0; k < subids[i].size(); k++) {
                        // loop through behs[subids[i][k]] to find which one has integer difference with mu
                        int pos = -1, diff = 0;
                        for (int l = 0; l < behs[subids[i][k]].size(); l++) {
                            Rational differ = behs[subids[i][k]][l].first - block_beh[i][j].first;
                            if (is_integer(differ)) {
                                pos = l;
                                diff = (int)(differ);
                                break;
                            }
                        }
                        // not found, move to the next integral
                        if (pos == -1) continue;

                        // exponent - dexp is the number of leading zeros in bd[i][j][k]
                        for (int l = 0; l < blen; l++) {
                            // loop through beh[subids[i][k]][pos] logs
                            for (int p = 0; p < logk + 1; p++) {
                                if (exps[subids[i][k]][pos].size() > p) {
                                    Poly term = inverse_poly(times_poly(exps[subids[i][k]][pos][p], bn[i][l][k], totalorder + 1), bd[i][l][k], 
                                        exponent[i][l][k] - dexp[i], diff);
                                    // logs are in reverse order
                                    int first = l + (logk - p) * blen;
                                    for (int q = 0; q < term.size(); q++) nh[first + q * olen] += term[q];  
                                }
                            }
                        }
                    }

                    // rescale the non-homogeneous terms
                    // rescale_nh(nh, block_beh[i][j], blen, scale[i]);

                    // size = blocks[i].size() * (1 + logk) * (totalorder + 2) 
                    std::vector<Eq> sp = gen_homo_eqs(i, {mu, logk}, totalorder);

                    // perform sparse gaussian elimination on sp
                    std::vector<int> relation, residue;
                    sparse_gaussian(sp, nh, blen, len, relation, residue, schop);

                    std::set<int> solved;
                    for (int k = 0; k < relation.size(); k++) solved.insert(sp[relation[k]].begin()->first);
                    // pick out the unsolved variables from relations as the basis
                    std::vector<int> basis;
                    for (int k = 0; k < olen * (totalorder - exorder + 1); k++) {
                        if (!solved.count(k)) basis.push_back(k);
                    }

                    ulen = basis.size();
                    variables.push_back(ulen);

                    // back substitute the solved variables
                    bb[j].resize(len, Complex(0, 0, workpre));
                    if (ulen > 0) {
                        kk[j].resize(len);
                        for (int k = 0; k < len; k++) kk[j][k].resize(ulen, Complex(0, 0, workpre));
                        // initialize kk as unit vector of length basis.size()
                        for (int k = 0; k < ulen; k++) kk[j][basis[k]][k] = Complex(1, 0, workpre);
                    }

                    // loop through the relation in reverse
                    for (int k = relation.size() - 1; k >= 0; k--) {
                        if (sp[relation[k]].size() == 1) continue;
                        auto it = sp[relation[k]].begin();
                        int id = it->first;

                        // loop through the second to the last element in the map sp[relation[k]], safe for ulen = 0
                        it++;
                        for (; it != sp[relation[k]].end(); it++) {
                            if (it->first == -1) {
                                bb[j][id] += it->second;
                            } else {
                                for (int l = 0; l < ulen; l++) kk[j][id][l] -= it->second * kk[j][it->first][l];
                                bb[j][id] -= it->second * bb[j][it->first];
                            }
                        }
                    }
                } else {
                    bb[j].resize(len);
                    ulen = variables[j];
                    if (ulen > 0) {
                        kk[j].resize(len);
                        for (int k = 0; k < len; k++) kk[j][k].resize(ulen);
                    }
                }

                // rescale the expansion point and the matching point. not enabled in bbsum and kksum for now.
                // Complex x1_rescaled = x1 / scale[i][1], x2_rescaled = x2 / scale[i][1];

                // sums up bb[j] and kk[j]
                std::vector<Complex> vec = bbsum(x1, x2, mu, blen, logk, totalorder, bb[j], prescription);
                // add bbsum to finalvec
                for (int k = 0; k < blen; k++) finalvec[k] -= vec[k];
                if (ulen > 0) {
                    std::vector<std::vector<Complex>> mat = kksum(x1, x2, mu, blen, logk, totalorder, kk[j], prescription);
                    // join kksum to finalmat
                    for (int k = 0; k < blen; k++) finalmat[k].insert(finalmat[k].end(), mat[k].begin(), mat[k].end());
                }
            }

            // subtract bc[blocks[i]] from finalvec
            for (int j = 0; j < blen; j++) finalvec[j] += bc[blocks[i][j]];
            // construct the augmented matrix with finalmat and finalvec
            for (int j = 0; j < blen; j++) finalmat[j].push_back(finalvec[j]);

            // sums up elements in variables as allvar
            int allvar = 0;
            for (int i = 0; i < variables.size(); i++) allvar += variables[i];

            if (allvar > blen) {
                throw std::runtime_error("singular_expansion: too many unsolved variables in block " + std::to_string(i)
                    + ". Try increasing exorder.");
            }

            std::vector<std::vector<Complex>> extra_relations;
            if (allvar < blen) {
                // // sort the rows of finalmat according to the number of zeros in each row
                // std::sort(finalmat.begin(), finalmat.end(), [&](std::vector<Complex>& a, std::vector<Complex>& b) {
                //     int counta = 0, countb = 0;
                //     for (int i = 0; i < a.size(); i++) {
                //         if (is_zero(a[i], chop)) counta++;
                //     } 
                //     for (int i = 0; i < b.size(); i++) {
                //         if (is_zero(b[i], chop)) countb++;
                //     }
                //     return counta > countb;
                // });
                ensure_full_rank(finalmat);
                extra_relations.resize(blen - allvar);
                for (int j = 0; j < blen - allvar; j++) extra_relations[j] = finalmat[j + allvar];
                // drop the last blen - allvar rows of finalmat
                finalmat.erase(finalmat.end() - blen + allvar, finalmat.end());
            }

            // solve the linear system
            std::vector<Complex> solution;
            row_reduce(finalmat);
            int err = solve_matrix(finalmat, solution, chop);
            if (err == 1) {
                mhandler << "singular_expansion: Matching equation has no solutions. Inconsistent diffeq and bc." << std::endl;
                throw std::runtime_error("Error: Inconsistent linear system.");
            } else if (err == 2) {
                mhandler << "singular_expansion: Matching equation has infinite solutions. Not handled yet." << std::endl;
                throw std::runtime_error("Error: Not handled yet.");
            }

            if (extra_relations.size() > 0) {
                mhandler << "Warning: Dropped " << blen - allvar << " rows from finalmat in block " << i 
                    << " with integrals " << block_integrals(blocks[i]) << ", difference: {";
                for (int j = 0; j < extra_relations.size(); j++) {
                    Complex sum = Complex(0, 0, workpre);
                    for (int k = 0; k < allvar; k++) sum += solution[k] * extra_relations[j][k];
                    sum -= extra_relations[j][allvar];
                    mhandler << sum << " ";
                }
                mhandler << "}" << std::endl;
            }

            // initialize res with all zero
            for (int j = 0; j < blen; j++) {
                exps[blocks[i][j]].resize(rlen);
                for (int k = 0; k < rlen; k++) {
                    int logk = block_beh[i][k].second;
                    exps[blocks[i][j]][k].resize(1 + logk);
                    for (int l = 0; l < 1 + logk; l++) {
                        exps[blocks[i][j]][k][l].resize(totalorder + 1);
                        for (int n = 0; n < totalorder + 1; n++) exps[blocks[i][j]][k][l][n] = Complex(0, 0, workpre);
                    }
                }
            }

            // fill in res with solution to eta^totalorder
            for (int j = 0; j < rlen; j++) {
                int basis = variables[j], start = 0;
                // sol is range(sum of the first j-1 elements, sum of first j elements in solution)
                for (int k = 0; k < j; k++) start += variables[k];
                std::vector<Complex> sol = std::vector<Complex>(solution.begin() + start, solution.begin() + start + variables[j]);

                // loop through kk[j] with stride olen
                int logk = block_beh[i][j].second;
                int olen = blen * (1 + logk);
                for (int k = 0; k < blen; k++) {
                    for (int l = 0; l < 1 + logk; l++) {
                        // logs are in reverse order
                        int first = (logk - l) * blen + k;
                        // safe for basis = 0
                        for (int n = 0; n < totalorder + 1; n++) {
                            for (int m = 0; m < basis; m++) exps[blocks[i][k]][j][l][n] += kk[j][first + olen * n][m] * sol[m];
                            exps[blocks[i][k]][j][l][n] += bb[j][first + olen * n];
                        }
                    }
                }
            }

            if (t == 0) {
                // save exps to try_exps for filter
                try_exps.resize(blen);
                for (int j = 0; j < blen; j++) {
                    try_exps[j] = exps[blocks[i][j]];
                }

                // save chopped bb and kk for tryorder1 (t==1)
                bbsave = bb;
                kksave = kk;
                variablessave = variables;
            }

            // filter behaviors
            if (t == 1) {
                // filter logk and modify beh[i]. assuming only one redundant logk
                for (int j = 0; j < rlen; j++) {
                    int logk = block_beh[i][j].second;
                    Real coe = abs(pow(abs_dist, block_beh[i][j].first) * pow(log_weight, logk));

                    // shift beh if leading 0s
                    int zeros = shiftorder;
                    for (int k = 0; k < blen; k++) {
                        for (int l = 0; l < 1 + logk; l++) {
                            int pos = first_nonzero(try_exps[k][j][l], schop);
                            if (pos == -1) continue;
                            zeros = std::min(zeros, pos);
                        }
                    }
                    // plus one to beh
                    for (int k = 0; k < blen; k++) {
                        behs[blocks[i][k]][j].first += zeros;
                    }
                    block_beh[i][j].first += zeros;

                    // try filter
                    if (rlen == 1 && logk == 0) continue; 

                    bool drop = true;
                    for (int k = 0; k < blen; k++) {
                        bool all_zero = zero_test(tryorder1, exps[blocks[i][k]][j][logk], abs_powers, coe, dchop)
                            && zero_test(tryorder2, try_exps[k][j][logk], abs_powers, coe, dchop);
                        bool ratio = ratio_test(tryorder1, exps[blocks[i][k]][j][logk], try_exps[k][j][logk], chop);
                        if (!(all_zero || ratio)) {
                            drop = false;
                            break;
                        }
                    }
                    if (!drop) continue; // no need to filter

                    if (logk == 0) {
                        // remove the whole behavior
                        for (int k = 0; k < blen; k++) {
                            exps[blocks[i][k]].erase(exps[blocks[i][k]].begin() + j);
                            try_exps[k].erase(try_exps[k].begin() + j);
                            behs[blocks[i][k]].erase(behs[blocks[i][k]].begin() + j);
                        }
                        block_beh[i].erase(block_beh[i].begin() + j);
                        j--;
                        rlen--;
                    } else {
                        // drop the last logk
                        for (int k = 0; k < blen; k++) {
                            exps[blocks[i][k]][j].pop_back();
                            try_exps[k][j].pop_back();
                            behs[blocks[i][k]][j].second--;
                        }
                        block_beh[i][j].second--;
                    }
                }
            }
        }
        // rescale back res with scale[i]
        // res.rescale(blocks[i], scale[i]);
    }
    exorder = exordersave;

    // truncate res to order
    for (int i = 0; i < bc.size(); i++) {
        for (int j = 0; j < exps[i].size(); j++) {
            for (int k = 0; k < exps[i][j].size(); k++) {
                exps[i][j][k].resize(order + 1);
            }
        }
    }
    return ;
}

////////////////////// FOR INFINITY ////////////////////////

// not the same algorithm as desolver, should require a little higher exorder
// patterns structure: region, power of integrals
std::vector<std::vector<int>> MPSolver::determine_boundary_order(std::string x1_s, std::vector<std::vector<Rational>>& patterns_) {
    auto patterns = patterns_;
    Complex x1;
    if (x1_s == "infinity" || x1_s == "inf" || x1_s == "Infinity" || x1_s == "Inf") {
        x1 = Complex(0, 0, workpre);
        matrix_inverse();
        for (auto& region : patterns) {
            for (auto& p : region) p = -p;
        }
    } else {
        x1 = parse_point(x1_s, workpre);
        matrix_translation(x1);
    }

    std::vector<std::vector<int>> boundary_orders;
    Real schop = sparse_chop(workpre);

    // loop through patterns
    for (int i = 0; i < patterns.size(); i++) {
        std::vector<int> region_order(patterns[i].size(), -1);

        // find the min of patterns[i]
        Rational min = patterns[i][0];
        for (int j = 0; j < patterns[i].size(); j++) {
            if (patterns[i][j] < min) min = patterns[i][j];
        }
        // find the difference between min and patterns[i]
        std::vector<int> diff(patterns[i].size());
        for (int j = 0; j < patterns[i].size(); j++) diff[j] = int(patterns[i][j] - min);

        // loop through the blocks
        for (int j = 0; j < blocks.size(); j++) {
            int blen = blocks[j].size();
            int len = blen * (2 * exorder + 2);

            Complex mu(min);
            // size = blocks[i].size() * (1 + logk) * (totalorder + 2) 
            std::vector<Eq> sp = gen_homo_eqs(j, {mu, 0}, 2 * exorder);

            // initialize nh with all zeros
            std::vector<Complex> nh(len, 0);
            // perform sparse gaussian elimination on sp
            std::vector<int> relation, residue;
            sparse_gaussian(sp, nh, blen, len, relation, residue, schop);

            std::set<int> solved;
            for (int k = 0; k < relation.size(); k++) solved.insert(sp[relation[k]].begin()->first);
            // pick out the unsolved variables from relations as the basis
            std::vector<int> basis;
            for (int k = 0; k < blen * (exorder + 1); k++) {
                if (!solved.count(k)) basis.push_back(k);
            }

            // loop though basis
            for (int k = 0; k < basis.size(); k++) {
                int bo = basis[k] / blen;
                int bi = basis[k] % blen;
                if (bo >= exorder) {
                    throw std::runtime_error("determine_boundary_order: basis order out of range. Try increasing exorder");
                }
                if (region_order[blocks[j][bi]] < bo - diff[blocks[j][bi]]) region_order[blocks[j][bi]] = bo - diff[blocks[j][bi]];
            }
        }
        boundary_orders.push_back(region_order);
    }
    return boundary_orders;
}

// coeffs structure: region, integral, map of leading coefficients
void MPSolver::singular_expansion(std::string x1_s, std::vector<Rational>& patterns_, Mat<BCSslim>& bcs, AsySer& res) {
    ScopedTimer timer("singular_expansion", 1);
    auto patterns = patterns_;
    Complex x1;
    if (x1_s == "infinity" || x1_s == "inf" || x1_s == "Infinity" || x1_s == "Inf") {
        x1 = Complex(0, 0, workpre);
        matrix_inverse();
        for (auto& region : patterns) region = -region;
    } else {
        x1 = parse_point(x1_s, workpre);
        matrix_translation(x1);
    }

    int totalorder = order + exorder;
    Real schop = sparse_chop(workpre);

    int rlen = patterns.size(), n_mi = bcs[0].size();
    res.point = x1;
    std::vector<std::vector<Region>>& behs = res.behaviors;
    behs.resize(n_mi);
    for (int i = 0; i < n_mi; i++) {
        behs[i].resize(rlen);
        for (int j = 0; j < rlen; j++) {
            behs[i][j] = {patterns[j], 0};
        }
    }
    // structure: bc.size(), beh[i].size(), 1 + logk, order + 1
    std::vector<std::vector<Mat<Complex>>>& exps = res.asyser;
    exps.resize(n_mi);
    for (int i = 0; i < n_mi; i++) {
        exps[i].resize(rlen);
        for (int j = 0; j < rlen; j++) {
            exps[i][j].resize(1);
            for (int k = 0; k < 1; k++) {
                exps[i][j][k].resize(totalorder + 1);
                for (int l = 0; l < totalorder + 1; l++) exps[i][j][k][l] = Complex(0, 0, workpre);
            }
        }
    }

    // add dexp to exponent
    std::vector<int> dexp(blocks.size());
    exponent.resize(blocks.size());
    for (int i = 0; i < blocks.size(); i++) {
        exponent[i].resize(blocks[i].size());
        dexp[i] = infinity_exact_orders ? infinity_dx_orders[i] : first_nonzero(dx[i], schop);
        for (int j = 0; j < blocks[i].size(); j++) {
            exponent[i][j].resize(subids[i].size());
            for (int k = 0; k < subids[i].size(); k++) exponent[i][j][k] = dexp[i] + (infinity_exact_orders ? infinity_bd_orders[i][j][k] : first_nonzero(bd[i][j][k], schop));
        }
    }

    // loop through patterns
    for (int i = 0; i < patterns.size(); i++) {
        // loop through the blocks
        for (int j = 0; j < blocks.size(); j++) {
            int blen = blocks[j].size();
            int logk = 0;
            int olen = blen * (1 + logk);
            int len = blen * (totalorder + 2);

            // construct non-homogeneous terms of this behavior from sub_blocks
            std::vector<Complex> nh(len, Complex(0, 0, workpre));
            for (int k = 0; k < subids[j].size(); k++) {
                // exponent - dexp is the number of leading zeros in bd[i][j][k]
                for (int l = 0; l < blen; l++) {
                    // loop through beh[subids[i][k]][i] logs
                    for (int p = 0; p < logk + 1; p++) {
                        if (exps[subids[j][k]][i].size() > p) {
                            // as inverse_poly discards less than -1 orders, so times_poly first
                            Poly term = inverse_poly(times_poly(exps[subids[j][k]][i][p], bn[j][l][k]), bd[j][l][k], 
                                exponent[j][l][k] - dexp[j], 0);
                            // logs are in reverse order
                            int first = l + (logk - p) * blen;
                            for (int q = 0; q < term.size(); q++) nh[first + q * olen] += term[q];     
                        }
                    }
                }
            }

            // size = blocks[i].size() * (1 + logk) * (totalorder + 2) 
            std::vector<Eq> sp = gen_homo_eqs(j, {(Complex)patterns[i], 0}, totalorder);

            // perform sparse gaussian elimination on sp
            std::vector<int> relation, residue;
            sparse_gaussian(sp, nh, blen, len, relation, residue, schop);

            // initialize bb with all zero
            std::vector<Complex> bb(len, Complex(0, 0, workpre));

            // insert boundary condition
            for (int k = 0; k < blen; k++) {
                for (const auto& it : bcs[i][blocks[j][k]]) {
                    bb[k + it.first * olen] = it.second;
                }
            }

            // loop through the relation in reverse
            for (int k = relation.size() - 1; k >= 0; k--) {
                if (sp[relation[k]].size() == 1) continue;
                auto it = sp[relation[k]].begin();
                int id = it->first;

                // loop through the second to the last element in the map sp[relation[k]], safe for ulen = 0
                it++;
                for (; it != sp[relation[k]].end(); it++) {
                    if (it->first == -1) {
                        bb[id] += it->second;
                    } else {
                        bb[id] -= it->second * bb[it->first];
                    }
                }

                // boundary condition check
                auto& spoly = bcs[i][blocks[j][id % blen]];
                if (spoly.find(id / olen) != spoly.end()) {
                    // if we use boundary conversion, no need to subtract bc, comment out the following line
                    bb[id] -= spoly[id / olen];
                    // continue; // skip boundary condition check
                    Complex diff = bb[id] - spoly[id / olen];
                    if (abs(diff) > schop) {
                        mhandler << "Warning: boundary condition not consistent for integral " << blocks[j][id % blen] <<
                         " at order " << id / olen << " in region " << patterns[i] << ", difference: " << diff << std::endl;
                    }
                }
            }

            int zeros = 0;
            // Not used for now: because shift to behavior in current version is not significant,
            // and requires a code restructure (input, subbeh or blocks <-> patterns...), which is not worth the effort for now
            // bool all_zero = true;
            // for (int n = 0; n < shiftorder + 1; n++) {
            //     for (int k = 0; k < blen; k++) {
            //         for (int l = 0; l < 1 + logk; l++) {
            //             int first = k + (logk - l) * blen;
            //             if (!is_zero(bb[first + olen * n], schop)) {
            //                 all_zero = false;
            //                 break;
            //             }
            //         }
            //         if (!all_zero) break;
            //     }
            //     if (all_zero) zeros++;
            //     else break;
            // }
            // // plus one to beh
            // for (int k = 0; k < blen; k++) {
            //     behs[blocks[j][k]][i].first += zeros;
            // }

            // fill in res with solution to totalorder, with offset zeros
            for (int k = 0; k < blen; k++) {
                for (int l = 0; l < 1 + logk; l++) {
                    int first = k + (logk - l) * blen;
                    for (int n = 0; n < totalorder + 1 - zeros; n++) {
                        exps[blocks[j][k]][i][l][n] = bb[first + olen * (n + zeros)];
                    }
                }
            }
        }

        // truncate the series to order
        for (int j = 0; j < n_mi; j++) {
            for (int l = 0; l < 1; l++) exps[j][i][l].resize(order + 1);
        }
    }
    return ;
}


// Convert basis for boundary condition conversion
// Returns error code: 0 = success, 1 = inconsistent boundary conditions, 2 = insufficient boundary conditions
static int convert_basis(std::vector<Eq>& sp, std::vector<int>& relation, 
    std::vector<int>& basis, std::vector<Complex>& solution, 
    std::vector<int>& bc, std::vector<Complex>& values,
    int workpre, Real& schop) {
    
    solution.clear();
    
    // also covers the case pos==-1, so we are safe
    if (bc.size() < basis.size()) {
        return 2;
    }

    // if basis is not contained in bc, a conversion is needed
    std::set<int> conversion;
    std::set<int> bcset(bc.begin(), bc.end());
    for (auto it = basis.begin(); it != basis.end(); it++) {
        if (!bcset.count(*it)) conversion.insert(*it);
    }

    if (conversion.empty()) {
        for (int k = 0; k < basis.size(); k++) {
            for (int l = 0; l < bc.size(); l++) {
                if (bc[l] == basis[k]) {
                    solution.push_back(values[l]);
                    break;
                }
            }
        }
    } else {
        int max_bc = *std::max_element(bc.begin(), bc.end());

        std::map<int, std::vector<Complex>> con_kk;
        std::map<int, Complex> con_bb;
        // loop through basis to initialize con_kk and con_bb
        for (int k = 0; k < basis.size(); k++) {
            con_kk[basis[k]] = std::vector<Complex>(basis.size(), Complex(0, 0, workpre));
            con_bb[basis[k]] = Complex(0, 0, workpre);
            con_kk[basis[k]][k] = Complex(1, 0, workpre);
        }

        for (int k = relation.size() - 1; k >= 0; k--) {
            auto it = sp[relation[k]].begin();
            int id = it->first;
            if (id > max_bc) break;

            con_kk[id] = std::vector<Complex>(basis.size(), Complex(0, 0, workpre));
            // loop through the second to the last element in the map sp[relation[k]]
            it++;
            for (; it != sp[relation[k]].end(); it++) {
                if (it->first == -1) {
                    con_bb[id] += it->second;
                } else {
                    for (int l = 0; l < basis.size(); l++) con_kk[id][l] -= it->second * con_kk[it->first][l];
                    con_bb[id] -= it->second * con_bb[it->first];
                }
            }
        }

        // construct matrix for conversion
        std::vector<std::vector<Complex>> convmat(bc.size());
        for (int k = 0; k < bc.size(); k++) {
            if (con_kk.find(bc[k]) != con_kk.end()) convmat[k] = con_kk[bc[k]];
            else convmat[k] = std::vector<Complex>(bc.size(), Complex(0, 0, workpre));
            // augument with boundary condition
            convmat[k].push_back(-con_bb[bc[k]]);
            // std::pair<int, int> bc_key = {logk - (bc[k] % olen) / blen, bc[k] / olen + differ};
            convmat[k].back() += values[k]; 
        }

        // solve the matrix equation
        if (!convmat.empty()) {
            row_reduce(convmat);
            int err = solve_matrix(convmat, solution, schop);
            return err;
        }
    }
    
    return 0;
}

static int rand_int(int min, int max) {
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(min, max);
    return dist(rng);
}

// bcs structure: region, integrals, (log, order) -> value
std::vector<std::string> MPSolver::determine_input_order(std::string x1_s) {
    Complex x1;
    if (x1_s == "infinity" || x1_s == "inf" || x1_s == "Infinity" || x1_s == "Inf") {
        x1 = Complex(0, 0, workpre);
        matrix_inverse();
    } else {
        x1 = parse_point(x1_s, workpre);
        matrix_translation(x1);
    }

    Real schop = sparse_chop(workpre);
    std::vector<std::string> input_order;
    input_order.reserve(bool_matrix.size());

    // loop through the blocks
    for (int i = 0; i < blocks.size(); i++) {
        std::vector<std::vector<Region>> essential_beh = find_pow_log(i, x1_s);
        auto block_beh = merge_behavior(essential_beh, false, false);
        int blen = blocks[i].size();
        int rlen = block_beh.size();

        // loop through patterns
        for (int j = 0; j < rlen; j++) {
            Complex mu = block_beh[j].first;
            int logk = block_beh[j].second;
            int olen = blen * (1 + logk);
            int len = olen * (exorder + 2);

            std::vector<Complex> nh(len, Complex(0, 0, workpre));
            std::vector<Eq> sp = gen_homo_eqs(i, {mu, logk}, exorder);

            // perform sparse gaussian elimination on sp
            std::vector<int> relation, residue;
            sparse_gaussian(sp, nh, blen, len, relation, residue, schop);

            std::set<int> solved;
            for (int k = 0; k < relation.size(); k++) solved.insert(sp[relation[k]].begin()->first);
            // pick out the unsolved 
            std::vector<int> basis;
            for (int k = 0; k < blen * (exorder / 2 + 1); k++) {
                if (!solved.count(k)) basis.push_back(k);
            }

            // count the number of bc with log
            std::vector<int> nologs;
            std::vector<int> lowest_order(blen, -1);
            int min_order = exorder + 1;
            for (int k = 0; k < basis.size(); k++) {
                if (logk - (basis[k] % olen) / blen == 0) {
                    nologs.push_back(basis[k]);
                    lowest_order[basis[k] % blen] = std::max(lowest_order[basis[k] % blen], basis[k] / olen);
                    min_order = std::min(min_order, basis[k] / olen);
                }
            }

            int new_bcs = basis.size() - nologs.size();
            if (new_bcs > 0) {
                std::vector<int> bc(basis.size());
                for (int k = 0; k < nologs.size(); k++) bc[k] = nologs[k];

                // try alternative basis from solved variables
                int tryorder = exorder / 2;
                std::vector<int> alternative;
                alternative.reserve(blen * tryorder);
                auto it = solved.begin();
                for (int k = 0; k < blen * tryorder && it != solved.end(); it++) {
                    if ((*it) / olen < min_order) continue;
                    // if the solved variable is not logk, we can use it as alternative basis
                    if (logk - ((*it) % olen) / blen == 0) {
                        alternative.push_back(*it);
                        if (lowest_order[*it % blen] == -1) {
                            // equivalent to add privilege for missing index during sorting
                            lowest_order[*it % blen] = (*it) / olen;
                        }
                        k++;
                    }
                }

                if (new_bcs > alternative.size()) {
                    throw std::runtime_error("determine_input_order: not enough alternative basis. Try increasing exorder.");
                }
                // sort the alternative basis, by its difference with lowest_order
                std::sort(alternative.begin(), alternative.end(), [&](int a, int b) {
                    return (a / olen - lowest_order[a % blen]) < (b / olen - lowest_order[b % blen]);
                });

                // random values for alternative basis, safe for conversion check
                std::vector<Complex> values;
                for (int k = 0; k < alternative.size(); k++) {
                    values.push_back(Rational(rand_int(1, 100), rand_int(1, 100)));
                }

                int err = -1;
                std::vector<Complex> solution;
                for (int k = 0; k < int(alternative.size()) - new_bcs + 1; k++) {
                    for (int l = 0; l < new_bcs; l++) {
                        bc[nologs.size() + l] = alternative[k + l];
                    }
                    
                    err = convert_basis(sp, relation, basis, solution, bc, values, workpre, schop);
                    if (err == 0) {
                        basis = bc;
                        break;
                    }
                }
                if (err != 0) throw std::runtime_error("determine_input_order: conversion failed. Try increasing exorder.");
            }

            // convert basis to string
            for (int k = 0; k < basis.size(); k++) {
                if ((basis[k] / olen) >= exorder / 2) {
                    throw std::runtime_error("determine_input_order: basis order out of range. Try increasing exorder.");
                }
                Rational power = block_beh[j].first + basis[k] / olen;
                int index = blocks[i][basis[k] % blen];
                std::string key = power.str() + ", " + std::to_string(logk - (basis[k] % olen) / blen);
                std::string str = "BC[" + std::to_string(index + 1) + ", " + key + "]";
                input_order.push_back(str);
            }
        }
    }

    return input_order;
}

// bcs structure: region, integrals, (log, order) -> value
void MPSolver::singular_expansion(std::string x1_s, std::vector<Rational>& patterns_, Mat<BCS>& bcs, AsySer& res) {
    ScopedTimer timer("singular_general", 1);
    auto patterns = patterns_;
    Complex x1;
    if (x1_s == "infinity" || x1_s == "inf" || x1_s == "Infinity" || x1_s == "Inf") {
        x1 = Complex(0, 0, workpre);
        matrix_inverse();
        for (auto& region : patterns) region = -region;
    } else {
        x1 = parse_point(x1_s, workpre);
        matrix_translation(x1);
    }

    int totalorder = order + exorder;
    Real schop = sparse_chop(workpre);

    int n_mi = bcs[0].size();
    res.point = x1;
    std::vector<std::vector<Region>> block_beh(blocks.size());
    std::vector<std::vector<Region>>& behs = res.behaviors;
    behs.resize(n_mi);
    // structure: bc.size(), beh[i].size(), 1 + logk, order + 1
    std::vector<std::vector<Mat<Complex>>>& exps = res.asyser;
    exps.resize(n_mi);

    // add dexp to exponent
    std::vector<int> dexp(blocks.size());
    exponent.resize(blocks.size());
    for (int i = 0; i < blocks.size(); i++) {
        exponent[i].resize(blocks[i].size());
        dexp[i] = infinity_exact_orders ? infinity_dx_orders[i] : first_nonzero(dx[i], schop);
        for (int j = 0; j < blocks[i].size(); j++) {
            exponent[i][j].resize(subids[i].size());
            for (int k = 0; k < subids[i].size(); k++) exponent[i][j][k] = dexp[i] + (infinity_exact_orders ? infinity_bd_orders[i][j][k] : first_nonzero(bd[i][j][k], schop));
        }
    }

    // loop through the blocks
    for (int i = 0; i < blocks.size(); i++) {
        std::vector<std::vector<Region>> essential_beh = find_pow_log(i, x1_s);
        std::vector<std::vector<Region>> merged_beh;

        // merge the behaviors of the sub blocks, consider integrals separately
        for (int j = 0; j < blocks[i].size(); j++) {
            // find the maximal in exponent[i][j]
            int max = 0;
            if (exponent[i][j].size() != 0) max = *max_element(exponent[i][j].begin(), exponent[i][j].end()) - 1;
            if (max < 0) max = 0;

            std::vector<std::vector<Region>> sub_beh(sub_blocks[i].size());
            for (int k = 0; k < sub_blocks[i].size(); k++) {
                sub_beh[k] = block_beh[sub_blocks[i][k]];
                // subtract max in every element in sub_beh[k].first
                if (max != 0) {
                    for (int l = 0; l < sub_beh[k].size(); l++) sub_beh[k][l].first -= max;
                }
            }
            std::vector<Region> sub = merge_behavior(sub_beh, false);

            // put essential behavior in the front because sub could be empty
            merged_beh.push_back(merge_behavior({essential_beh[j], sub}, true));
        }
        // merge the behaviors in the blocks[i]
        block_beh[i] = merge_behavior(merged_beh, false, false);

        // find the intersection of block_beh[i] and patterns
        std::set<int> found;
        for (int j = 0; j < block_beh[i].size(); j++) {
            for (int k = 0; k < patterns.size(); k++) {
                Rational diff = block_beh[i][j].first - patterns[k];
                if (is_integer(diff)) {
                    block_beh[i][j].first = diff < 0 ? block_beh[i][j].first : patterns[k]; // choose the smaller one
                    found.insert(j);
                    break;
                }
            }
        }
        std::vector<Region> block_beh_intersect;
        for (int j = 0; j < block_beh[i].size(); j++) {
            if (found.count(j)) block_beh_intersect.push_back(block_beh[i][j]);
        }
        std::swap(block_beh[i], block_beh_intersect);
        
        // integral-wise behaviors
        for (int j = 0; j < blocks[i].size(); j++) behs[blocks[i][j]] = block_beh[i];

        int blen = blocks[i].size();
        int rlen = block_beh[i].size();

        // initilize exps for integrals in this block
        for (int j = 0; j < blen; j++) {
            exps[blocks[i][j]].resize(rlen);
            for (int k = 0; k < rlen; k++) {
                int logk = block_beh[i][k].second;
                exps[blocks[i][j]][k].resize(logk + 1);
                for (int l = 0; l < logk + 1; l++) {
                    exps[blocks[i][j]][k][l].resize(totalorder + 1);
                    for (int m = 0; m < totalorder + 1; m++) exps[blocks[i][j]][k][l][m] = Complex(0, 0, workpre);
                }
            }
        }   

        // loop through patterns
        for (int j = 0; j < rlen; j++) {
            Complex mu = block_beh[i][j].first;
            int logk = block_beh[i][j].second;
            int olen = blen * (1 + logk);
            int len = olen * (totalorder + 2);

            // construct non-homogeneous terms of this behavior from sub_blocks
            std::vector<Complex> nh(len, Complex(0, 0, workpre));
            for (int k = 0; k < subids[i].size(); k++) {
                // loop through behs[subids[i][k]] to find which one has integer difference with mu
                int pos = -1, diff = 0;
                for (int l = 0; l < behs[subids[i][k]].size(); l++) {
                    Rational differ = behs[subids[i][k]][l].first - block_beh[i][j].first;
                    if (is_integer(differ)) {
                        pos = l;
                        diff = (int)(differ);
                        break;
                    }
                }
                // not found, move to the next integral
                if (pos == -1) continue;

                // exponent - dexp is the number of leading zeros in bd[i][j][k]
                for (int l = 0; l < blen; l++) {
                    // loop through beh[subids[i][k]][pos] logs
                    for (int p = 0; p < logk + 1; p++) {
                        if (exps[subids[i][k]][pos].size() > p) {
                            Poly term = inverse_poly(times_poly(exps[subids[i][k]][pos][p], bn[i][l][k]), bd[i][l][k], 
                                exponent[i][l][k] - dexp[i], diff);
                            // logs are in reverse order
                            int first = l + (logk - p) * blen;
                            for (int q = 0; q < term.size(); q++) nh[first + q * olen] += term[q];  
                        }
                    }
                }
            }

            // size = blocks[i].size() * (1 + logk) * (totalorder + 2) 
            std::vector<Eq> sp = gen_homo_eqs(i, {mu, logk}, totalorder);

            // perform sparse gaussian elimination on sp
            std::vector<int> relation, residue;
            sparse_gaussian(sp, nh, blen, len, relation, residue, schop);

            // initialize bb with all zero
            std::vector<Complex> bb(len, Complex(0, 0, workpre));

            // insert boundary condition
            int pos = -1, differ = 0;
            for (int k = 0; k < patterns.size(); k++) {
                Rational diff = block_beh[i][j].first - patterns[k];
                if (is_integer(diff)) {
                    pos = k;
                    differ = (int)(diff);
                    break;
                }
            }

            // Note: the basis we pick out here could be different from determine_boundary_order
            //       since we consider nh here, some terms maybe determined by nh alone
            
            std::set<int> solved;
            for (int k = 0; k < relation.size(); k++) solved.insert(sp[relation[k]].begin()->first);
            // pick out the unsolved 
            std::vector<int> basis;
            for (int k = 0; k < olen * (order + 1); k++) {
                if (!solved.count(k)) basis.push_back(k);
            }

            // input boundary condition
            std::vector<int> bc;
            for (int k = 0; k < blen; k++) {
                if (pos == -1) continue;
                for (const auto& it : bcs[pos][blocks[i][k]]) {
                    // logs are in reverse order
                    if (differ <= it.first.second) {
                        bc.push_back(k + (logk - it.first.first) * blen + (it.first.second - differ) * olen);
                    } else if(!is_zero(it.second, schop)) {
                        mhandler << "Warning: boundary condition not consistent for integral " << blocks[i][k] << " at order " 
                            << it.first.second << " in region " << patterns[pos] << ", difference: " << it.second << std::endl;
                    }
                }
            }

            std::vector<Complex> values;
            for (int k = 0; k < bc.size(); k++) {
                std::pair<int, int> bc_key = {logk - (bc[k] % olen) / blen, bc[k] / olen + differ};
                values.push_back(bcs[pos][blocks[i][bc[k] % blen]][bc_key]);
            }
            
            std::vector<Complex> solution;
            int err = convert_basis(sp, relation, basis, solution, bc, values, workpre, schop);
            if (err == 2) {
                mhandler << "singular_expansion: insufficient boundary conditions for block " << i << " with integrals "
                    << block_integrals(blocks[i]) << " in region " << region_string(block_beh[i][j]) << "!" << std::endl;
                throw std::runtime_error("Error: insufficient boundary conditions! Try adding more BCs in the block.");
            } else if (err == 1) {
                mhandler << "singular_expansion: inconsistent boundary conditions for block " << i << " with integrals "
                    << block_integrals(blocks[i]) << " in region " << region_string(block_beh[i][j]) << "!" << std::endl;
                throw std::runtime_error("Error: inconsistent boundary conditions! Try adjusting or removing some BCs in the block.");
            }

            for (int k = 0; k < basis.size(); k++) {
                bb[basis[k]] = solution[k];
            }

            // loop through the relation in reverse
            for (int k = relation.size() - 1; k >= 0; k--) {
                if (sp[relation[k]].size() == 1) continue;
                auto it = sp[relation[k]].begin();
                int id = it->first;

                // loop through the second to the last element in the map sp[relation[k]], safe for ulen = 0
                it++;
                for (; it != sp[relation[k]].end(); it++) {
                    if (it->first == -1) {
                        bb[id] += it->second;
                    } else {
                        bb[id] -= it->second * bb[it->first];
                    }
                }

                // boundary condition check
                if (pos == -1) continue;
                auto& spoly = bcs[pos][blocks[i][id % blen]];
                std::pair<int, int> bc_key = {logk - (id % olen) / blen, id / olen + differ};
                if (spoly.find(bc_key) != spoly.end()) {
                    // if we use boundary conversion, no need to subtract bc, comment out the following line
                    // bb[id] -= spoly[bc_key];
                    // continue; // skip boundary condition check altogether
                    Complex diff = bb[id] - spoly[bc_key];
                    if (abs(diff) > schop) {
                        mhandler << "Warning: boundary condition not consistent for integral " << blocks[i][id % blen] << " at order " 
                            << id / olen << " in region " << patterns[pos] << ", difference: " << diff << std::endl;
                    }
                }
            }

            int zeros = 0;
            bool all_zero = true;
            for (int n = 0; n < shiftorder + 1; n++) {
                for (int k = 0; k < blen; k++) {
                    for (int l = 0; l < 1 + logk; l++) {
                        int first = k + (logk - l) * blen;
                        if (!is_zero(bb[first + olen * n], schop)) {
                            all_zero = false;
                            break;
                        }
                    }
                    if (!all_zero) break;
                }
                if (n == shiftorder && all_zero) {
                    // seems all zero, no need to continue
                    zeros = 0;
                    break;
                }
                if (all_zero) zeros++;
                else break;
            }
            // plus one to beh
            for (int k = 0; k < blen; k++) {
                behs[blocks[i][k]][j].first += zeros;
            }
            block_beh[i][j].first += zeros;

            // fill in res with solution to totalorder, with offset zeros
            for (int k = 0; k < blen; k++) {
                for (int l = 0; l < 1 + logk; l++) {
                    int first = k + (logk - l) * blen;
                    for (int n = 0; n < totalorder + 1 - zeros; n++) {
                        exps[blocks[i][k]][j][l][n] = bb[first + olen * (n + zeros)];
                    }
                }
            }

            // the 2 * exorder is only empirical
            if (!filter) continue; 
            if (rlen == 1 && logk == 0) continue; // no need to filter

            bool drop = true;
            for (int k = 0; k < blen; k++) {
                // if res[blocks[i][k]][j][logk] are all zero,
                if(first_nonzero(exps[blocks[i][k]][j][logk], schop, 2 * exorder) != -1) {
                    drop = false;
                    break;
                }
            }
            if (!drop) continue; // no need to filter

            if (logk == 0) {
                // remove the whole behavior
                for (int k = 0; k < blen; k++) {
                    exps[blocks[i][k]].erase(exps[blocks[i][k]].begin() + j);
                    behs[blocks[i][k]].erase(behs[blocks[i][k]].begin() + j);
                }
                block_beh[i].erase(block_beh[i].begin() + j);
                j--;
                rlen--;
            } else {
                // drop the last logk
                for (int k = 0; k < blen; k++) {
                    exps[blocks[i][k]][j].pop_back();
                    behs[blocks[i][k]][j].second--;
                }
                block_beh[i][j].second--;
            }
        }
    }

    // truncate res to order
    for (int i = 0; i < n_mi; i++) {
        for (int j = 0; j < exps[i].size(); j++) {
            for (int k = 0; k < exps[i][j].size(); k++) {
                exps[i][j][k].resize(order + 1);
            }
        }
    }
    return ;
}

std::vector<Complex> MPSolver::amflow(std::vector<Rational>& patterns, Mat<BCSslim>& bcs, std::string direction, int method) {
    AsySer series;
    std::vector<Complex> bc;
    
    get_poles();
    std::vector<Complex> run = run_eta(direction);

    std::vector<Interval> seg_run;
    if (method == 0) {
        mhandler << "Running along " << run.size() << " regular points: ";
        for (auto& rp : run) mhandler << rp << " ";
        mhandler << std::endl;
    } else if (method == 1 || method == 2) {
        if (method == 1) {
            // still avoid all poles, but use matching
            seg_run = run_interval(run[0], run.back(), Method::All);
        } else if (method == 2) {
            // only consider 0
            seg_run = run_interval(run[0], run.back(), Method::Zero);
        }

        mhandler << "Running along " << seg_run.size() << " regular segments centered at: ";
        for (auto& rp : seg_run) mhandler << std::get<1>(rp) << " ";
        mhandler << std::endl;
    } else {
        throw std::invalid_argument("amflow: invalid method");
    };

    mhandler << "Solving around infinity first..." << std::endl;
    singular_expansion("Infinity", patterns, bcs, series);
    Complex dist = 1 / run[0];
    series.sum(dist, bc);

    mhandler << "Solving around regular points..." << std::endl;
    if (method == 0) {
        regular_run(run, bc);
    } else if (method == 1 || method == 2) {
        regular_run(seg_run, bc);
    };

    // // put run and bc to files for debugging
    // std::ofstream run_file("run.txt");
    // run_file << std::setprecision(workpre) << std::scientific;
    // printNested(run_file, run);
    // run_file.close();
    // std::ofstream bc_file("bc.txt");
    // bc_file << std::setprecision(workpre) << std::scientific;
    // printNested(bc_file, bc);
    // bc_file.close();

    mhandler << "Solving around zero last..." << std::endl;
    singular_expansion("0", run.back(), bc, series);

    // Pick zeroes from final combined series and return
    return pick_zero(series);
}

} // namespace desolver
