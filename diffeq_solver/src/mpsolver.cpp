#include <set>
#include <random>
#include <fstream>
#include <cmath>
#ifdef OPENMP
#include <omp.h>
#endif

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
    const size_t nb = blocks.size();
    dx.resize(nb);
    ax.resize(nb);
    bn.resize(nb);
    bd.resize(nb);
    ax_nz.resize(nb);
    bn_nz.resize(nb);
    bd_groups.resize(nb);

    for (size_t i = 0; i < nb; i++) {
        const size_t blen = blocks[i].size();
        const size_t slen = subids[i].size();
        ax[i].resize(blen, std::vector<Poly>(blen, Poly()));
        bn[i].resize(blen, std::vector<Poly>(slen, Poly()));
        bd[i].resize(blen, std::vector<Poly>(slen, Poly()));
        ax_nz[i].resize(blen);
        bn_nz[i].resize(blen);
        bd_groups[i].resize(blen);
        for (size_t j = 0; j < blen; ++j) {
            const int row_j = blocks[i][j];
            for (size_t k = 0; k < blen; ++k) {
                if (bool_matrix[row_j][blocks[i][k]]) ax_nz[i][j].push_back(static_cast<int>(k));
            }
            for (size_t k = 0; k < slen; ++k) {
                if (bool_matrix[row_j][subids[i][k]]) bn_nz[i][j].push_back(static_cast<int>(k));
            }
            // Group nonzero off-diagonal terms sharing identical exact bd0 denominator!
            std::visit([&](const auto& Elem) {
                for (int k : bn_nz[i][j]) {
                    bool placed = false;
                    for (auto& grp : bd_groups[i][j]) {
                        if (Elem.bd0[i][j][k] == Elem.bd0[i][j][grp[0]]) {
                            grp.push_back(k);
                            placed = true;
                            break;
                        }
                    }
                    if (!placed) bd_groups[i][j].push_back({k});
                }
            }, storage);
        }
    }

    // Build topological level-sets over block DAG for safe intra-step OpenMP parallelism
    std::vector<int> lvl(nb, 0);
    int max_lvl = 0;
    for (size_t i = 0; i < nb; ++i) {
        int l = 0;
        for (int sb : sub_blocks[i]) {
            if (lvl[sb] + 1 > l) l = lvl[sb] + 1;
        }
        lvl[i] = l;
        if (l > max_lvl) max_lvl = l;
    }
    block_levels.assign(max_lvl + 1, {});
    for (size_t i = 0; i < nb; ++i) {
        block_levels[lvl[i]].push_back(static_cast<int>(i));
    }
}

void MPSolver::print_dx(std::ostream& os) {
    for (size_t i = 0; i < dx.size(); i++) {
        os << "dx[" << i << "] = " << dx[i] << std::endl;
    }
    os << std::endl;
    return ;
}

void MPSolver::print_ax(std::ostream& os) {
    for (size_t i = 0; i < ax.size(); i++) {
        os << "ax[" << i << "]:" << std::endl;
        for (size_t j = 0; j < ax[i].size(); j++) {
            for (size_t k = 0; k < ax[i][j].size(); k++) {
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
    for (size_t i = 0; i < bn.size(); i++) {
        os << "bn[" << i << "]:" << std::endl;
        for (size_t j = 0; j < bn[i].size(); j++) {
            for (size_t k = 0; k < bn[i][j].size(); k++) {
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
    for (size_t i = 0; i < bd.size(); i++) {
        os << "bd[" << i << "]:" << std::endl;
        for (size_t j = 0; j < bd[i].size(); j++) {
            for (size_t k = 0; k < bd[i][j].size(); k++) {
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
    for (size_t i = 0; i < exponent.size(); i++) {
        os << "exponent[" << i << "]:" << std::endl;
        for (size_t j = 0; j < exponent[i].size(); j++) {
            for (size_t k = 0; k < exponent[i][j].size(); k++) {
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
    // Phase-2 C2: convert and shift ONLY structurally nonzero ax/bn/bd entries!
    std::visit([this, &x1](const auto& Elem) {
        const Complex zero_c(0, 0, workpre);
        const Complex one_c(1, 0, workpre);
        for (size_t i = 0; i < blocks.size(); i++) {
            to_complex(Elem.dx0[i], dx[i], workpre);
            poly_shift(dx[i], x1);
            for (size_t j = 0; j < blocks[i].size(); j++) {
                for (size_t k = 0; k < blocks[i].size(); k++) {
                    ax[i][j][k].assign(1, zero_c);
                }
                for (int k : ax_nz[i][j]) {
                    to_complex(Elem.ax0[i][j][k], ax[i][j][k], workpre);
                    poly_shift(ax[i][j][k], x1);
                }
                for (size_t k = 0; k < subids[i].size(); k++) {
                    bn[i][j][k].assign(1, zero_c);
                    bd[i][j][k].assign(1, one_c);
                }
                for (int k : bn_nz[i][j]) {
                    to_complex(Elem.bn0[i][j][k], bn[i][j][k], workpre);
                    to_complex(Elem.bd0[i][j][k], bd[i][j][k], workpre);
                    poly_shift(bn[i][j][k], x1);
                    poly_shift(bd[i][j][k], x1);
                }
            }
        }
    }, storage);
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
        Complex lambda = 1 / sqrt(min_scale_i * max_scale_i);
        scale[i].resize(max_order);
        scale[i][0] = Complex(1, 0, workpre);
        for (int j = 1; j < max_order; j++) {
            scale[i][j] = scale[i][j - 1] * lambda;
        }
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

////////////////////// FOR REGULAR POINTS (Phase-2 C2 + C4) ////////////////////////

std::vector<Poly> MPSolver::map_rational_expansion(int index, std::vector<Poly>& exps) {
    const size_t blen = blocks[index].size();
    const size_t nlen = exps[0].size();
    std::vector<Poly> nh(blen, Poly(nlen, Complex(0, 0, workpre)));
    if (sub_blocks[index].empty()) return nh;

    // Phase-2 C2+: group off-diagonal terms sharing identical bd0 denominator so inverse_poly
    // executes ONCE per distinct denominator per row (3x-6x fewer polynomial inversions + zero temp Poly copies!),
    // and parallelize independent block rows via OpenMP when not already inside a parallel loop!
    auto compute_row = [&](size_t i) {
        set_precision(workpre);
        const auto& groups = bd_groups[index][i];
        if (groups.empty()) return;
        if (groups.size() == 1) {
            const auto& grp = groups[0];
            for (int k : grp) {
                times_poly_add_inplace(nh[i], exps[subids[index][k]], bn[index][i][k], nlen);
            }
            inverse_poly_inplace(nh[i], bd[index][i][grp[0]]);
            return;
        }
        Poly acc(nlen, Complex(0, 0, workpre));
        for (const auto& grp : groups) {
            for (size_t n = 0; n < nlen; ++n) mpc_set_zero_exact(acc[n]);
            for (int k : grp) {
                times_poly_add_inplace(acc, exps[subids[index][k]], bn[index][i][k], nlen);
            }
            inverse_poly_inplace(acc, bd[index][i][grp[0]]);
            for (size_t n = 0; n < nlen; ++n) {
                if (!mpc_is_exact_zero(acc[n])) mpc_add_inplace(nh[i][n], acc[n]);
            }
        }
    };

#ifdef OPENMP
    if (blen > 1 && !omp_in_parallel() && (blen * nlen >= 500)) {
        #pragma omp parallel for schedule(static)
        for (int i = 0; i < static_cast<int>(blen); ++i) {
            compute_row(static_cast<size_t>(i));
        }
        return nh;
    }
#endif
    for (size_t i = 0; i < blen; i++) {
        compute_row(i);
    }
    return nh;
}

void MPSolver::regular_expansion_order(Complex x1, std::vector<Complex>& bc, RegSer& res, int step_order) {
    ScopedTimer timer("regular_expansion", 2);
    matrix_translation(x1);

    res.point = x1;
    std::vector<Poly>& exps = res.regser;
    const size_t target_len = static_cast<size_t>(step_order + 1);
    if (exps.size() != bc.size()) exps.resize(bc.size());
    for (size_t i = 0; i < bc.size(); i++) {
        if (exps[i].size() == target_len && exps[i][0].precision() == workpre) {
            exps[i][0] = bc[i];
            for (size_t k = 1; k < target_len; ++k) mpc_set_zero_exact(exps[i][k]);
        } else {
            exps[i].assign(target_len, Complex(0, 0, workpre));
            exps[i][0] = bc[i];
        }
    }

    auto solve_block = [&](int i) {
        set_precision(workpre);
        std::vector<Poly> nh = map_rational_expansion(i, exps);
        const int blen = static_cast<int>(blocks[i].size());
        const int dx_size = static_cast<int>(dx[i].size());
        const mpfr_prec_t bits = mpc_prec_bits(dx[i][0]);
        auto& sc = thread_mpc_scratch(bits);

        Complex inv_dx0(0, 0, workpre);
        mpc_inv_into(inv_dx0, dx[i][0]);
        Complex inv_n_dx0(0, 0, workpre);

        for (int n = 1; n <= step_order; n++) {
            inv_n_dx0 = inv_dx0;
            mpc_div_ui_inplace(inv_n_dx0, static_cast<unsigned long>(n));
            const int dd_max = std::min(dx_size, n);
            for (int j = 0; j < blen; j++) {
                const int row_idx = blocks[i][j];
                Complex& acc = exps[row_idx][n];
                acc = nh[j][n - 1];
                for (int dd = 1; dd < dd_max; dd++) {
                    if (!mpc_is_exact_zero(dx[i][dd]) && !mpc_is_exact_zero(exps[row_idx][n - dd])) {
                        mpc_mul_ui_sub_inplace(acc, static_cast<unsigned long>(n - dd), dx[i][dd], exps[row_idx][n - dd], sc.t1);
                    }
                }
                for (int k : ax_nz[i][j]) {
                    const int col_idx = blocks[i][k];
                    const auto& ax_jk = ax[i][j][k];
                    const int aa_max = std::min(static_cast<int>(ax_jk.size()), n);
                    for (int aa = 0; aa < aa_max; aa++) {
                        if (!mpc_is_exact_zero(ax_jk[aa]) && !mpc_is_exact_zero(exps[col_idx][n - aa - 1])) {
                            mpc_mul_add_inplace(acc, ax_jk[aa], exps[col_idx][n - aa - 1], sc.t1);
                        }
                    }
                }
                mpc_mul_inplace(acc, inv_n_dx0);
            }
        }
    };

    for (const auto& lvl_blocks : block_levels) {
#ifdef OPENMP
        if (lvl_blocks.size() > 1 && !omp_in_parallel() && (lvl_blocks.size() * step_order >= 600)) {
            #pragma omp parallel for schedule(dynamic)
            for (int idx = 0; idx < static_cast<int>(lvl_blocks.size()); ++idx) {
                solve_block(lvl_blocks[idx]);
            }
            continue;
        }
#endif
        for (int bi : lvl_blocks) {
            solve_block(bi);
        }
    }
}

void MPSolver::regular_expansion(Complex x1, std::vector<Complex>& bc, RegSer& res) {
    regular_expansion_order(std::move(x1), bc, res, order);
}

// perform expansion at a regular point x1 with boundary condition bc at x2
// Phase-2 C2+: flat column-major layout cols[blen+1][len] where all blen homogeneous columns
// AND the inhomogeneous bb column run 100% independently in parallel across OpenMP threads!
void MPSolver::regular_expansion(Complex x1, Complex x2, std::vector<Complex>& bc, RegSer& res) {
    ScopedTimer timer("regular_matching", 2);
    matrix_translation(x1);

    res.point = x1;
    std::vector<Poly>& exps = res.regser;
    exps.resize(bc.size());
    for (size_t i = 0; i < bc.size(); i++) {
        exps[i].assign(order + 1, Complex(0, 0, workpre));
    }

    const Complex dis = x2 - x1;

    auto solve_match_block = [&](int i) {
        set_precision(workpre);
        std::vector<Poly> nh = map_rational_expansion(i, exps);

        const int blen = static_cast<int>(blocks[i].size());
        const int len = blen * (order + 1);
        const int dx_size = static_cast<int>(dx[i].size());
        const int n_cols = blen + 1;

        Complex inv_dx0(0, 0, workpre);
        mpc_inv_into(inv_dx0, dx[i][0]);

        std::vector<std::vector<Complex>> cols(n_cols);
        std::vector<std::vector<Complex>> col_sums(n_cols, std::vector<Complex>(blen, Complex(0, 0, workpre)));

        auto run_column = [&](int c) {
            set_precision(workpre);
            auto& col = cols[c];
            col.assign(len, Complex(0, 0, workpre));
            const bool is_bb = (c == blen);
            if (!is_bb) {
                mpc_set_ui(col[c].backend().data(), 1UL, MPC_RNDNN);
            }

            const mpfr_prec_t bits = mpc_prec_bits(dx[i][0]);
            auto& sc = thread_mpc_scratch(bits);
            Complex inv_n_dx0(0, 0, workpre);

            for (int n = 1; n <= order; n++) {
                inv_n_dx0 = inv_dx0;
                mpc_div_ui_inplace(inv_n_dx0, static_cast<unsigned long>(n));
                const int n_off = n * blen;
                const int dd_max = std::min(dx_size, n);

                for (int j = 0; j < blen; j++) {
                    Complex& acc = col[j + n_off];
                    if (is_bb) acc = nh[j][n - 1];
                    for (int dd = 1; dd < dd_max; dd++) {
                        const Complex& prev = col[j + (n - dd) * blen];
                        if (!mpc_is_exact_zero(dx[i][dd]) && !mpc_is_exact_zero(prev)) {
                            mpc_mul_ui_sub_inplace(acc, static_cast<unsigned long>(n - dd), dx[i][dd], prev, sc.t1);
                        }
                    }
                    for (int k : ax_nz[i][j]) {
                        const auto& ax_jk = ax[i][j][k];
                        const int aa_max = std::min(static_cast<int>(ax_jk.size()), n);
                        for (int aa = 0; aa < aa_max; aa++) {
                            const Complex& prev = col[k + (n - aa - 1) * blen];
                            if (!mpc_is_exact_zero(ax_jk[aa]) && !mpc_is_exact_zero(prev)) {
                                mpc_mul_add_inplace(acc, ax_jk[aa], prev, sc.t1);
                            }
                        }
                    }
                    mpc_mul_inplace(acc, inv_n_dx0);
                }
            }

            const auto* dis_ptr = dis.backend().data();
            for (int j = 0; j < blen; j++) {
                Complex val = col[j + order * blen];
                auto* vptr = val.backend().data();
                for (int n = order - 1; n >= 0; --n) {
                    mpc_mul_fast_noalias(sc.t1, vptr, dis_ptr);
                    mpc_add_fast(vptr, sc.t1, col[j + n * blen].backend().data());
                }
                col_sums[c][j] = std::move(val);
            }
        };

#ifdef OPENMP
        if (!omp_in_parallel() && n_cols > 1 && (blen * order >= 400)) {
            #pragma omp parallel for schedule(static)
            for (int c = 0; c < n_cols; ++c) {
                run_column(c);
            }
        } else
#endif
        {
            for (int c = 0; c < n_cols; ++c) {
                run_column(c);
            }
        }

        Mat<Complex> finalmat(blen, std::vector<Complex>(blen + 1, Complex(0, 0, workpre)));
        for (int j = 0; j < blen; j++) {
            for (int c = 0; c < blen; c++) {
                finalmat[j][c] = col_sums[c][j];
            }
            finalmat[j][blen] = bc[blocks[i][j]] - col_sums[blen][j];
        }

        std::vector<Complex> solution;
        row_reduce(finalmat);
        int err = solve_matrix(finalmat, solution, compare_chop(workpre));
        if (err == 1) {
            throw std::runtime_error("regular_expansion: Inconsistent system of equations. "
                "Differential equation and boundary condition not consistent.");
        } else if (err == 2) {
            throw std::runtime_error("regular_expansion: The system of equations has infinite solutions. Not handled yet.");
        }

        auto combine_row = [&](int k) {
            set_precision(workpre);
            auto& sc = thread_mpc_scratch(mpc_prec_bits(dx[i][0]));
            const int row_idx = blocks[i][k];
            const auto& bb_col = cols[blen];
            for (int n = 0; n <= order; n++) {
                const int pos = k + n * blen;
                Complex& dst = exps[row_idx][n];
                dst = bb_col[pos];
                for (int c = 0; c < blen; c++) {
                    const Complex& kv = cols[c][pos];
                    if (!mpc_is_exact_zero(kv) && !mpc_is_exact_zero(solution[c])) {
                        mpc_mul_add_inplace(dst, kv, solution[c], sc.t1);
                    }
                }
            }
        };

#ifdef OPENMP
        if (!omp_in_parallel() && blen > 1 && (blen * order >= 600)) {
            #pragma omp parallel for schedule(static)
            for (int k = 0; k < blen; ++k) combine_row(k);
        } else
#endif
        {
            for (int k = 0; k < blen; ++k) combine_row(k);
        }
    };

    for (const auto& lvl_blocks : block_levels) {
#ifdef OPENMP
        if (lvl_blocks.size() > 1 && !omp_in_parallel() && (lvl_blocks.size() * order >= 600)) {
            #pragma omp parallel for schedule(dynamic)
            for (int idx = 0; idx < static_cast<int>(lvl_blocks.size()); ++idx) {
                solve_match_block(lvl_blocks[idx]);
            }
            continue;
        }
#endif
        for (int bi : lvl_blocks) {
            solve_match_block(bi);
        }
    }
}

void MPSolver::regular_run(std::vector<Complex>& run, std::vector<Complex>& bc) {
    ScopedTimer timer("regular_run", 1);
    RegSer res;
    // Target full working precision (workpre + 8) so adaptive truncation NEVER loses a single digit!
    const Real target_tail = pow(Real(10), -(workpre + 8));

    for (size_t i = 0; i + 1 < run.size(); i++) {
#ifdef OPENMP
        if (!omp_in_parallel() || verbosity >= Verbosity::verbose)
#endif
        {
            mhandler << "Running from " << run[i] << " to " << run[i + 1] << "..." << std::endl;
        }

        int step_order = order;
        const Real step_dist = abs(run[i + 1] - run[i]);
        // Phase-2 C4: certified full-workpre adaptive truncation when actual step ratio rho < 0.45
        if (!poles.empty() && step_dist > 0) {
            Real radius = abs(poles[0] - run[i]);
            for (size_t p = 1; p < poles.size(); ++p) {
                Real d = abs(poles[p] - run[i]);
                if (d < radius) radius = d;
            }
            if (radius > 0) {
                double rho = static_cast<double>(step_dist / radius);
                if (rho > 0.0 && rho < 0.45) {
                    int est = static_cast<int>(std::ceil((workpre + 16.0) * std::log(10.0) / (-std::log(rho)))) + 10;
                    if (est >= 25 && est < order - 12) {
                        step_order = est;
                    }
                }
            }
        }

        regular_expansion_order(run[i], bc, res, step_order);

        if (step_order < order) {
            bool certified = true;
            Real d_pow = pow(step_dist, step_order - 3);
            for (int k = step_order - 3; k <= step_order && certified; ++k) {
                for (size_t m = 0; m < res.regser.size(); ++m) {
                    Real scale = abs(res.regser[m][0]);
                    if (scale < 1) scale = 1;
                    if (abs(res.regser[m][k]) * d_pow > target_tail * scale) {
                        certified = false;
                        break;
                    }
                }
                d_pow *= step_dist;
            }
            if (!certified) {
                regular_expansion_order(run[i], bc, res, order);
            }
        }

        res.sum(run[i + 1], bc);
    }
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

    // Phase-2 C5+: exact O(1) rational fast path for 1x1 Fuchsian blocks at x1 = 0 or Infinity!
    // For d(x) f'(x) = a(x) f(x), regular point => r=0; simple pole => r = a[v_a] / d[v_d] (exact Rational!).
    if (blocks[index].size() == 1 && (x1_s == "0" || x1_s == "inf" || x1_s == "infinity" || x1_s == "Inf" || x1_s == "Infinity")) {
        bool solved_exact = false;
        Rational r_exact = 0;
        const bool is_inf = (x1_s != "0");
        std::visit([&](const auto& Elem) {
            using PolyT = typename std::decay_t<decltype(Elem.dx0)>::value_type;
            using T = typename PolyT::value_type;
            if constexpr (std::is_same_v<T, Rational>) {
                const auto& dxp = Elem.dx0[index];
                const auto& axp = Elem.ax0[index][0][0];
                if (!is_inf) {
                    int vd = -1, va = -1;
                    for (size_t k = 0; k < dxp.size(); ++k) if (dxp[k] != 0) { vd = static_cast<int>(k); break; }
                    for (size_t k = 0; k < axp.size(); ++k) if (axp[k] != 0) { va = static_cast<int>(k); break; }
                    if (va == -1 || (vd >= 0 && va >= vd)) {
                        r_exact = 0;
                        solved_exact = true;
                    } else if (vd >= 0 && va == vd - 1) {
                        r_exact = axp[va] / dxp[vd];
                        solved_exact = true;
                    }
                } else {
                    int maxd = static_cast<int>(dxp.size()) - 1;
                    int maxa = static_cast<int>(axp.size()) - 1;
                    while (maxd >= 0 && dxp[maxd] == 0) --maxd;
                    while (maxa >= 0 && axp[maxa] == 0) --maxa;
                    if (maxa < 0 || (maxd >= 0 && maxd - maxa >= 2)) {
                        r_exact = 0;
                        solved_exact = true;
                    } else if (maxd >= 0 && maxd - maxa == 1) {
                        // Under eta -> 1/eta: -eta^2 d(1/eta) f'(eta) = a(1/eta) f(eta) => r = -a_top / d_top
                        r_exact = -(axp[maxa] / dxp[maxd]);
                        solved_exact = true;
                    }
                }
            }
        }, storage);
        if (solved_exact) {
            return { { {r_exact, 0} } };
        }
    }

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
    std::vector<std::vector<int>> num_nz(len);

    int diff, size;
    int maxd = 0, maxa = 0;
    std::visit([&](const auto& Elem) {
        maxd = int(Elem.dx0[index].size()) - 1;
        for (int j = 0; j < len; j++) {
            for (int k : ax_nz[index][j]) {
                size = Elem.ax0[index][j][k].size();
                if (size - 1 > maxa) maxa = size - 1;
            }
        }
    }, storage);
    bool lr = maxd - 2 - maxa > 0;

    // Phase-2 C5: compute dxcopy ONCE per block instead of len*len times!
    Poly dxcopy;
    std::visit([&](const auto& Elem) {
        if (infinite) {
            diff = lr ? 0 : maxa - maxd + 2;
            dxcopy.resize(maxd + 1 + diff);
            for (int l = 0; l < diff; l++) dxcopy[l] = Complex(0, 0, fpl_wkpre);
            for (int l = 0; l < maxd + 1; l++) {
                dxcopy[l + diff] = to_complex(Elem.dx0[index][maxd - l], fpl_wkpre);
            }
            poly_times(dxcopy, Complex(-1, 0, fpl_wkpre));
        } else {
            to_complex(Elem.dx0[index], dxcopy, fpl_wkpre);
            poly_shift(dxcopy, x1);
        }
    }, storage);
    PolyLt dx_poly(0, dxcopy);

    for (int i = 0; i < len; i++) {
        numMatrix[i].resize(len);
        for (int j : ax_nz[index][i]) {
            Poly axcopy;
            std::visit([&](const auto& Elem) {
                if (infinite) {
                    size = int(Elem.ax0[index][i][j].size()) - 1;
                    diff = lr ? maxd - 2 - size : maxa - size;
                    axcopy.resize(size + 1 + diff);
                    for (int l = 0; l < diff; l++) axcopy[l] = Complex(0, 0, fpl_wkpre);
                    for (int l = 0; l < size + 1; l++) {
                        axcopy[l + diff] = to_complex(Elem.ax0[index][i][j][size - l], fpl_wkpre);
                    }
                } else {
                    to_complex(Elem.ax0[index][i][j], axcopy, fpl_wkpre);
                    poly_shift(axcopy, x1);
                }
            }, storage);
            numMatrix[i][j] = PolyLt(0, axcopy);
            if (!is_zero(numMatrix[i][j].coeffs[0], PolyLt::chop)) {
                num_nz[j].push_back(i); // column-major nonzero list: all l with numMatrix[l][k] != 0
            }
        }
    }

    // look up table for solutions of indicial equations
    std::vector<std::pair<PolyRat, std::vector<Region>>> eqs_sol;
    int cached_inv_order = -1;
    PolyLt inv_dx;

    for (int i = static_cast<int>(res.size()); i < len; i++) {
        bool flag = false;
        std::vector<Region> behavior;

        while (flag == false && fpl_order <= fpl_max_order) {
            if (cached_inv_order != fpl_order) {
                inv_dx = PolyLt(Complex(1, 0, fpl_wkpre), fpl_order) / dx_poly;
                cached_inv_order = fpl_order;
            }

            Mat<PolyLt> Mtilde;
            Mtilde.reserve(len + 1);
            std::vector<PolyLt> row;
            row.reserve(len);
            for (int j = 0; j < len; j++) {
                if (j == i) row.push_back(PolyLt(Complex(1, 0, fpl_wkpre), fpl_order));
                else row.push_back(PolyLt(Complex(0, 0, fpl_wkpre), fpl_order));
            }
            Mtilde.push_back(std::move(row));

        {
            ScopedTimer timer_inner("construct_Mtilde", 3);
            for (int j = 0; j < len; j++) {
                std::vector<PolyLt> rowd(len);
                auto& prev = Mtilde.back();
                for (int k = 0; k < len; k++) {
                    rowd[k] = prev[k].derivative();
                    // Sum sparse numerator terms first, then multiply ONCE by precomputed inv_dx!
                    bool has_sum = false;
                    PolyLt sum_num;
                    for (int l : num_nz[k]) {
                        if (is_zero(prev[l].coeffs[0], PolyLt::chop)) continue;
                        PolyLt prod = prev[l] * numMatrix[l][k];
                        if (!has_sum) {
                            sum_num = std::move(prod);
                            has_sum = true;
                        } else {
                            sum_num += prod;
                        }
                    }
                    if (has_sum) {
                        rowd[k] += sum_num * inv_dx;
                    }
                }
                Mtilde.push_back(std::move(rowd));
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
    for (size_t i = 0; i < blocks.size(); i++) {
        exponent[i].resize(blocks[i].size());
        dexp[i] = infinity_exact_orders ? infinity_dx_orders[i] : first_nonzero(dx[i], schop);
        for (size_t j = 0; j < blocks[i].size(); j++) {
            exponent[i][j].resize(subids[i].size());
            for (size_t k = 0; k < subids[i].size(); k++) exponent[i][j][k] = dexp[i] + (infinity_exact_orders ? infinity_bd_orders[i][j][k] : first_nonzero(bd[i][j][k], schop));
        }
    }

    std::vector<std::vector<Region>> block_beh(blocks.size());
    for (size_t i = 0; i < blocks.size(); i++) {
        std::vector<std::vector<Region>> essential_beh = find_pow_log(static_cast<int>(i), x1_s);
        std::vector<std::vector<Region>> merged_beh;

        for (size_t j = 0; j < blocks[i].size(); j++) {
            int max = 0;
            if (!exponent[i][j].empty()) max = *max_element(exponent[i][j].begin(), exponent[i][j].end()) - 1;
            if (max < 0) max = 0;

            std::vector<std::vector<Region>> sub_beh(sub_blocks[i].size());
            for (size_t k = 0; k < sub_blocks[i].size(); k++) {
                sub_beh[k] = block_beh[sub_blocks[i][k]];
                if (max != 0) {
                    for (size_t l = 0; l < sub_beh[k].size(); l++) sub_beh[k][l].first -= max;
                }
            }
            std::vector<Region> sub = merge_behavior(sub_beh, false);
            merged_beh.push_back(merge_behavior({essential_beh[j], sub}, true));
        }
        block_beh[i] = merge_behavior(merged_beh, false, false);
    }

    std::vector<std::vector<Region>> res(bool_matrix.size());
    for (size_t i = 0; i < blocks.size(); i++) {
        for (size_t j = 0; j < blocks[i].size(); j++) {
            res[blocks[i][j]] = block_beh[i];
        }
    }
    return res;
}

// equation order: increasing in order, decreasing in logk
// Phase-2 C1: build contiguous sorted flat-vector Eq directly using raw MPC + ax_nz!
std::vector<Eq> MPSolver::gen_homo_eqs(int index, const std::pair<Complex, int>& beh, int totalorder) {
    Real schop = sparse_chop(workpre);
    const mpfr_exp_t schop_exp = real_get_exp(schop);

    int blen = static_cast<int>(blocks[index].size());
    int logk = beh.second;
    int olen = blen * (1 + logk);
    int len = olen * (totalorder + 2);
    std::vector<Eq> res(len);

    const int dx_size = static_cast<int>(dx[index].size());
    const mpfr_prec_t bits = mpc_prec_bits(dx[index][0]);
    auto& sc = thread_mpc_scratch(bits);

    // Precompute (m + beh.first) for m = 0 .. totalorder + 1 ONCE!
    std::vector<Complex> shift_mu(totalorder + 2, Complex(0, 0, workpre));
    for (int m = 0; m <= totalorder + 1; ++m) {
        mpc_add_ui(shift_mu[m].backend().data(), beh.first.backend().data(), static_cast<unsigned long>(m), MPC_RNDNN);
    }

    int i = 0, n = 0, b = 0, k = 0;
    while (i < len) {
        auto& eq = res[i];
        eq.reserve(dx_size * 2 + ax_nz[index][b].size() * 4);

        const int j_dx_max = std::min(dx_size, n + 1);
        for (int j = 0; j < j_dx_max; j++) {
            const Complex& dval = dx[index][j];
            if (mpc_is_exact_zero(dval)) continue;
            Complex coeff(0, 0, workpre);
            mpc_mul(coeff.backend().data(), shift_mu[n - j].backend().data(), dval.backend().data(), MPC_RNDNN);
            eq.push_raw(i - olen * j, std::move(coeff));
            if (k != 0) {
                Complex lcoeff(0, 0, workpre);
                mpc_mul_ui(lcoeff.backend().data(), dval.backend().data(), static_cast<unsigned long>(1 + logk - k), MPC_RNDNN);
                eq.push_raw(i - olen * j - blen, std::move(lcoeff));
            }
        }
        for (int l : ax_nz[index][b]) {
            const auto& ax_bl = ax[index][b][l];
            const int j_ax_max = std::min(static_cast<int>(ax_bl.size()), n);
            for (int j = 0; j < j_ax_max; j++) {
                const Complex& aval = ax_bl[j];
                if (mpc_is_exact_zero(aval)) continue;
                Complex neg_a(0, 0, workpre);
                mpc_neg(neg_a.backend().data(), aval.backend().data(), MPC_RNDNN);
                eq.push_raw(i - olen * (j + 1) + l - b, std::move(neg_a));
            }
        }

        eq.finalize_sort_merge(schop, schop_exp);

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

        const bool single_nolog_block = (block_beh[i].size() == 1 && block_beh[i][0].second == 0);
        const mpfr_prec_t bits_block = mpc_prec_bits(dx[i][0]);
        auto& sc_blk = thread_mpc_scratch(bits_block);

        for (size_t t = 0; t < 3; t++) {
            if (!filter || order <= tryorder2 || single_nolog_block) t = 2;

            // first time, tryorder2, second time, chop to obtain tryorder1 automatically, third time, full order
            if (t == 0) {
                totalorder = tryorder2 + exorder;
            } else if (t == 1) {
                totalorder = tryorder1 + exorder;
            } else if (t == 2) {
                totalorder = order + exorder;
            }

            rlen = static_cast<int>(block_beh[i].size());
            std::vector<std::vector<Complex>> bb(rlen);
            std::vector<std::vector<std::vector<Complex>>> kk(rlen);

            std::vector<Complex> finalvec(blen, Complex(0, 0, workpre));
            std::vector<std::vector<Complex>> finalmat(blen);
            std::vector<int> variables(rlen, 0);

            if (t == 1) {
                bb = bbsave;
                kk = kksave;
                variables = variablessave;
            }

            std::vector<std::vector<Complex>> beh_vecs(rlen);
            std::vector<std::vector<std::vector<Complex>>> beh_mats(rlen);

            auto solve_behavior = [&](int j) {
                set_precision(workpre);
                auto& sc_loc = thread_mpc_scratch(bits_block);
                Real schop_loc = schop;
                Complex mu(block_beh[i][j].first, 0, workpre);
                int logk = block_beh[i][j].second;
                int olen = blen * (1 + logk);
                int len = olen * (totalorder + 2);
                int ulen = 0;

                if (t == 0 || t == 2) {
                    std::vector<Complex> nh(len, Complex(0, 0, workpre));
                    for (size_t k = 0; k < subids[i].size(); k++) {
                        int pos = -1, diff = 0;
                        for (size_t l = 0; l < behs[subids[i][k]].size(); l++) {
                            Rational differ = behs[subids[i][k]][l].first - block_beh[i][j].first;
                            if (is_integer(differ)) {
                                pos = static_cast<int>(l);
                                diff = (int)(differ);
                                break;
                            }
                        }
                        if (pos == -1) continue;

                        for (int l = 0; l < blen; l++) {
                            if (!bool_matrix[blocks[i][l]][subids[i][k]]) continue;
                            for (int p = 0; p < logk + 1; p++) {
                                if (static_cast<int>(exps[subids[i][k]][pos].size()) > p) {
                                    Poly term = inverse_poly(times_poly(exps[subids[i][k]][pos][p], bn[i][l][k], totalorder + 1), bd[i][l][k],
                                        exponent[i][l][k] - dexp[i], diff);
                                    int first = l + (logk - p) * blen;
                                    for (size_t q = 0; q < term.size(); q++) {
                                        if (!mpc_is_exact_zero(term[q])) {
                                            mpc_add_inplace(nh[first + q * olen], term[q]);
                                        }
                                    }
                                }
                            }
                        }
                    }

                    std::vector<Eq> sp = gen_homo_eqs(i, {mu, logk}, totalorder);

                    std::vector<int> relation, residue;
                    sparse_gaussian(sp, nh, blen, len, relation, residue, schop_loc);

                    std::vector<uint8_t> solved(len, 0);
                    for (size_t k = 0; k < relation.size(); k++) {
                        const int lead_v = sp[relation[k]].begin()->first;
                        if (lead_v >= 0 && lead_v < len) solved[lead_v] = 1;
                    }
                    std::vector<int> basis;
                    const int basis_lim = olen * (totalorder - exorder + 1);
                    for (int k = 0; k < basis_lim; k++) {
                        if (!solved[k]) basis.push_back(k);
                    }

                    ulen = static_cast<int>(basis.size());
                    variables[j] = ulen;

                    bb[j].assign(len, Complex(0, 0, workpre));
                    if (ulen > 0) {
                        kk[j].assign(len, std::vector<Complex>(ulen, Complex(0, 0, workpre)));
                        for (int k = 0; k < ulen; k++) {
                            mpc_set_ui(kk[j][basis[k]][k].backend().data(), 1UL, MPC_RNDNN);
                        }
                    }

                    for (int k = static_cast<int>(relation.size()) - 1; k >= 0; k--) {
                        const auto& eq_entries = sp[relation[k]].entries;
                        if (eq_entries.size() <= 1) continue;
                        const int id = eq_entries[0].first;
                        Complex& bb_id = bb[j][id];
                        if (ulen > 0) {
                            auto& kk_id = kk[j][id];
                            for (size_t idx = 1; idx < eq_entries.size(); ++idx) {
                                const int col = eq_entries[idx].first;
                                const Complex& coeff = eq_entries[idx].second;
                                if (col == -1) {
                                    mpc_add_inplace(bb_id, coeff);
                                } else {
                                    const auto& kk_col = kk[j][col];
                                    for (int l = 0; l < ulen; l++) {
                                        if (!mpc_is_exact_zero(kk_col[l])) {
                                            mpc_mul_sub_inplace(kk_id[l], coeff, kk_col[l], sc_loc.t1);
                                        }
                                    }
                                    if (!mpc_is_exact_zero(bb[j][col])) {
                                        mpc_mul_sub_inplace(bb_id, coeff, bb[j][col], sc_loc.t1);
                                    }
                                }
                            }
                        } else {
                            for (size_t idx = 1; idx < eq_entries.size(); ++idx) {
                                const int col = eq_entries[idx].first;
                                const Complex& coeff = eq_entries[idx].second;
                                if (col == -1) {
                                    mpc_add_inplace(bb_id, coeff);
                                } else if (!mpc_is_exact_zero(bb[j][col])) {
                                    mpc_mul_sub_inplace(bb_id, coeff, bb[j][col], sc_loc.t1);
                                }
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

                Complex x1_loc = x1;
                Complex x2_loc = x2;
                beh_vecs[j] = bbsum(x1_loc, x2_loc, mu, blen, logk, totalorder, bb[j], prescription);
                if (ulen > 0) {
                    beh_mats[j] = kksum(x1_loc, x2_loc, mu, blen, logk, totalorder, kk[j], prescription);
                }
            };

#ifdef OPENMP
            if (rlen > 1 && !omp_in_parallel() && (rlen * totalorder * blen >= 500)) {
                #pragma omp parallel for schedule(dynamic)
                for (int j = 0; j < rlen; j++) {
                    solve_behavior(j);
                }
            } else
#endif
            {
                for (int j = 0; j < rlen; j++) {
                    solve_behavior(j);
                }
            }

            // Deterministic merge across j = 0..rlen-1
            for (int j = 0; j < rlen; j++) {
                for (int k = 0; k < blen; k++) mpc_sub_inplace(finalvec[k], beh_vecs[j][k]);
                if (variables[j] > 0) {
                    for (int k = 0; k < blen; k++) finalmat[k].insert(finalmat[k].end(), beh_mats[j][k].begin(), beh_mats[j][k].end());
                }
            }

            for (int j = 0; j < blen; j++) mpc_add_inplace(finalvec[j], bc[blocks[i][j]]);
            for (int j = 0; j < blen; j++) finalmat[j].push_back(std::move(finalvec[j]));

            int allvar = 0;
            for (size_t v = 0; v < variables.size(); v++) allvar += variables[v];

            if (allvar > blen) {
                throw std::runtime_error("singular_expansion: too many unsolved variables in block " + std::to_string(i)
                    + ". Try increasing exorder.");
            }

            std::vector<std::vector<Complex>> extra_relations;
            if (allvar < blen) {
                ensure_full_rank(finalmat);
                extra_relations.resize(blen - allvar);
                for (int j = 0; j < blen - allvar; j++) extra_relations[j] = finalmat[j + allvar];
                finalmat.erase(finalmat.end() - blen + allvar, finalmat.end());
            }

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

            if (!extra_relations.empty()) {
                mhandler << "Warning: Dropped " << blen - allvar << " rows from finalmat in block " << i
                    << " with integrals " << block_integrals(blocks[i]) << ", difference: {";
                for (size_t j = 0; j < extra_relations.size(); j++) {
                    Complex sum(0, 0, workpre);
                    for (int k = 0; k < allvar; k++) mpc_mul_add_inplace(sum, solution[k], extra_relations[j][k], sc_blk.t1);
                    mpc_sub_inplace(sum, extra_relations[j][allvar]);
                    mhandler << sum << " ";
                }
                mhandler << "}" << std::endl;
            }

            for (int j = 0; j < blen; j++) {
                exps[blocks[i][j]].resize(rlen);
                for (int k = 0; k < rlen; k++) {
                    int logk = block_beh[i][k].second;
                    exps[blocks[i][j]][k].resize(1 + logk);
                    for (int l = 0; l < 1 + logk; l++) {
                        exps[blocks[i][j]][k][l].assign(totalorder + 1, Complex(0, 0, workpre));
                    }
                }
            }

            for (int j = 0; j < rlen; j++) {
                int basis = variables[j], start = 0;
                for (int k = 0; k < j; k++) start += variables[k];

                int logk = block_beh[i][j].second;
                int olen = blen * (1 + logk);
                for (int k = 0; k < blen; k++) {
                    const int row_idx = blocks[i][k];
                    for (int l = 0; l < 1 + logk; l++) {
                        int first = (logk - l) * blen + k;
                        auto& dst_poly = exps[row_idx][j][l];
                        for (int n = 0; n < totalorder + 1; n++) {
                            dst_poly[n] = bb[j][first + olen * n];
                            if (basis > 0) {
                                const auto& kk_row = kk[j][first + olen * n];
                                for (int m = 0; m < basis; m++) {
                                    if (!mpc_is_exact_zero(kk_row[m]) && !mpc_is_exact_zero(solution[start + m])) {
                                        mpc_mul_add_inplace(dst_poly[n], kk_row[m], solution[start + m], sc_blk.t1);
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // If we took the exact single-pass shortcut (rlen==1, logk==0), apply the exact leading-zero shift
            if (t == 2 && single_nolog_block && filter && order > tryorder2) {
                int zeros = shiftorder;
                for (int k = 0; k < blen; k++) {
                    int pos = first_nonzero(exps[blocks[i][k]][0][0], schop);
                    if (pos == -1) continue;
                    zeros = std::min(zeros, pos);
                }
                if (zeros > 0 && zeros < totalorder - order) {
                    for (int k = 0; k < blen; k++) {
                        behs[blocks[i][k]][0].first += zeros;
                        auto& poly = exps[blocks[i][k]][0][0];
                        for (int n = 0; n <= order; ++n) poly[n] = std::move(poly[n + zeros]);
                    }
                    block_beh[i][0].first += zeros;
                }
            }

            if (t == 0) {
                try_exps.resize(blen);
                for (int j = 0; j < blen; j++) {
                    try_exps[j] = exps[blocks[i][j]];
                }
                bbsave = bb;
                kksave = kk;
                variablessave = variables;
            }

            if (t == 1) {
                for (int j = 0; j < rlen; j++) {
                    int logk = block_beh[i][j].second;
                    Real coe = abs(pow(abs_dist, block_beh[i][j].first) * pow(log_weight, logk));

                    int zeros = shiftorder;
                    for (int k = 0; k < blen; k++) {
                        for (int l = 0; l < 1 + logk; l++) {
                            int pos = first_nonzero(try_exps[k][j][l], schop);
                            if (pos == -1) continue;
                            zeros = std::min(zeros, pos);
                        }
                    }
                    for (int k = 0; k < blen; k++) {
                        behs[blocks[i][k]][j].first += zeros;
                    }
                    block_beh[i][j].first += zeros;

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
                    if (!drop) continue;

                    if (logk == 0) {
                        for (int k = 0; k < blen; k++) {
                            exps[blocks[i][k]].erase(exps[blocks[i][k]].begin() + j);
                            try_exps[k].erase(try_exps[k].begin() + j);
                            behs[blocks[i][k]].erase(behs[blocks[i][k]].begin() + j);
                        }
                        block_beh[i].erase(block_beh[i].begin() + j);
                        j--;
                        rlen--;
                    } else {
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
    const mpfr_exp_t schop_exp = real_get_exp(schop);
    for (size_t i = 0; i < patterns.size(); i++) {
        // loop through the blocks
        for (size_t j = 0; j < blocks.size(); j++) {
            int blen = static_cast<int>(blocks[j].size());
            int logk = 0;
            int olen = blen * (1 + logk);
            int len = blen * (totalorder + 2);
            auto& sc = thread_mpc_scratch(mpc_prec_bits(dx[j][0]));

            // construct non-homogeneous terms of this behavior from sub_blocks
            std::vector<Complex> nh(len, Complex(0, 0, workpre));
            for (int l = 0; l < blen; l++) {
                // Phase-2 C2: iterate ONLY over structurally nonzero bn_nz entries!
                for (int k : bn_nz[j][l]) {
                    for (int p = 0; p < logk + 1; p++) {
                        if (static_cast<int>(exps[subids[j][k]][i].size()) > p) {
                            Poly term = inverse_poly(times_poly(exps[subids[j][k]][i][p], bn[j][l][k]), bd[j][l][k],
                                exponent[j][l][k] - dexp[j], 0);
                            int first = l + (logk - p) * blen;
                            for (size_t q = 0; q < term.size(); q++) {
                                if (!mpc_is_exact_zero(term[q])) {
                                    mpc_add_inplace(nh[first + q * olen], term[q]);
                                }
                            }
                        }
                    }
                }
            }

            std::vector<Eq> sp = gen_homo_eqs(static_cast<int>(j), {(Complex)patterns[i], 0}, totalorder);

            std::vector<int> relation, residue;
            sparse_gaussian(sp, nh, blen, len, relation, residue, schop);

            std::vector<Complex> bb(len, Complex(0, 0, workpre));

            for (int k = 0; k < blen; k++) {
                for (const auto& it : bcs[i][blocks[j][k]]) {
                    if (it.first < 0) {
                        throw std::out_of_range(
                            "singular_expansion: negative boundary expansion order " + std::to_string(it.first)
                            + " for integral " + std::to_string(blocks[j][k]) + " (Pattern must be max exponent in congruence class).");
                    }
                    const int idx = k + it.first * olen;
                    if (idx < len) {
                        bb[idx] = it.second;
                    }
                }
            }

            // Raw allocation-free MPC back-substitution
            for (int k = static_cast<int>(relation.size()) - 1; k >= 0; k--) {
                const auto& eq_entries = sp[relation[k]].entries;
                if (eq_entries.size() <= 1) continue;
                const int id = eq_entries[0].first;
                Complex& bb_id = bb[id];

                for (size_t idx = 1; idx < eq_entries.size(); ++idx) {
                    const int col = eq_entries[idx].first;
                    const Complex& coeff = eq_entries[idx].second;
                    if (col == -1) {
                        mpc_add_inplace(bb_id, coeff);
                    } else if (!mpc_is_exact_zero(bb[col])) {
                        mpc_mul_sub_inplace(bb_id, coeff, bb[col], sc.t1);
                    }
                }

                // boundary condition check
                auto& spoly = bcs[i][blocks[j][id % blen]];
                auto b_it = spoly.find(id / olen);
                if (b_it != spoly.end()) {
                    mpc_sub_inplace(bb_id, b_it->second);
                    Complex diff = bb_id - b_it->second;
                    if (!fast_lt_chop(diff, schop, schop_exp)) {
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
        auto& sc_gen = thread_mpc_scratch(mpc_prec_bits(dx[i][0]));
        const mpfr_exp_t schop_exp_gen = real_get_exp(schop);
        for (int j = 0; j < rlen; j++) {
            Complex mu = block_beh[i][j].first;
            int logk = block_beh[i][j].second;
            int olen = blen * (1 + logk);
            int len = olen * (totalorder + 2);

            // construct non-homogeneous terms of this behavior from sub_blocks
            std::vector<Complex> nh(len, Complex(0, 0, workpre));
            for (size_t k = 0; k < subids[i].size(); k++) {
                int pos = -1, diff = 0;
                for (size_t l = 0; l < behs[subids[i][k]].size(); l++) {
                    Rational differ = behs[subids[i][k]][l].first - block_beh[i][j].first;
                    if (is_integer(differ)) {
                        pos = static_cast<int>(l);
                        diff = (int)(differ);
                        break;
                    }
                }
                if (pos == -1) continue;

                for (int l = 0; l < blen; l++) {
                    if (!bool_matrix[blocks[i][l]][subids[i][k]]) continue;
                    for (int p = 0; p < logk + 1; p++) {
                        if (static_cast<int>(exps[subids[i][k]][pos].size()) > p) {
                            Poly term = inverse_poly(times_poly(exps[subids[i][k]][pos][p], bn[i][l][k]), bd[i][l][k],
                                exponent[i][l][k] - dexp[i], diff);
                            int first = l + (logk - p) * blen;
                            for (size_t q = 0; q < term.size(); q++) {
                                if (!mpc_is_exact_zero(term[q])) {
                                    mpc_add_inplace(nh[first + q * olen], term[q]);
                                }
                            }
                        }
                    }
                }
            }

            std::vector<Eq> sp = gen_homo_eqs(i, {mu, logk}, totalorder);

            std::vector<int> relation, residue;
            sparse_gaussian(sp, nh, blen, len, relation, residue, schop);

            std::vector<Complex> bb(len, Complex(0, 0, workpre));

            int pos = -1, differ = 0;
            for (size_t k = 0; k < patterns.size(); k++) {
                Rational diff = block_beh[i][j].first - patterns[k];
                if (is_integer(diff)) {
                    pos = static_cast<int>(k);
                    differ = (int)(diff);
                    break;
                }
            }

            std::vector<uint8_t> solved(len, 0);
            for (size_t k = 0; k < relation.size(); k++) {
                const int lv = sp[relation[k]].begin()->first;
                if (lv >= 0 && lv < len) solved[lv] = 1;
            }
            std::vector<int> basis;
            for (int k = 0; k < olen * (order + 1); k++) {
                if (!solved[k]) basis.push_back(k);
            }

            std::vector<int> bc;
            for (int k = 0; k < blen; k++) {
                if (pos == -1) continue;
                for (const auto& it : bcs[pos][blocks[i][k]]) {
                    if (differ <= it.first.second) {
                        bc.push_back(k + (logk - it.first.first) * blen + (it.first.second - differ) * olen);
                    } else if (!fast_lt_chop(it.second, schop, schop_exp_gen)) {
                        mhandler << "Warning: boundary condition not consistent for integral " << blocks[i][k] << " at order "
                            << it.first.second << " in region " << patterns[pos] << ", difference: " << it.second << std::endl;
                    }
                }
            }

            std::vector<Complex> values;
            for (size_t k = 0; k < bc.size(); k++) {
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

            for (size_t k = 0; k < basis.size(); k++) {
                bb[basis[k]] = solution[k];
            }

            for (int k = static_cast<int>(relation.size()) - 1; k >= 0; k--) {
                const auto& eq_entries = sp[relation[k]].entries;
                if (eq_entries.size() <= 1) continue;
                const int id = eq_entries[0].first;
                Complex& bb_id = bb[id];

                for (size_t idx = 1; idx < eq_entries.size(); ++idx) {
                    const int col = eq_entries[idx].first;
                    const Complex& coeff = eq_entries[idx].second;
                    if (col == -1) {
                        mpc_add_inplace(bb_id, coeff);
                    } else if (!mpc_is_exact_zero(bb[col])) {
                        mpc_mul_sub_inplace(bb_id, coeff, bb[col], sc_gen.t1);
                    }
                }

                if (pos == -1) continue;
                auto& spoly = bcs[pos][blocks[i][id % blen]];
                std::pair<int, int> bc_key = {logk - (id % olen) / blen, id / olen + differ};
                auto b_it = spoly.find(bc_key);
                if (b_it != spoly.end()) {
                    Complex diff = bb_id - b_it->second;
                    if (!fast_lt_chop(diff, schop, schop_exp_gen)) {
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
                        if (!fast_lt_chop(bb[first + olen * n], schop, schop_exp_gen)) {
                            all_zero = false;
                            break;
                        }
                    }
                    if (!all_zero) break;
                }
                if (n == shiftorder && all_zero) {
                    zeros = 0;
                    break;
                }
                if (all_zero) zeros++;
                else break;
            }
            for (int k = 0; k < blen; k++) {
                behs[blocks[i][k]][j].first += zeros;
            }
            block_beh[i][j].first += zeros;

            for (int k = 0; k < blen; k++) {
                for (int l = 0; l < 1 + logk; l++) {
                    int first = k + (logk - l) * blen;
                    for (int n = 0; n < totalorder + 1 - zeros; n++) {
                        exps[blocks[i][k]][j][l][n] = bb[first + olen * (n + zeros)];
                    }
                }
            }

            if (!filter) continue;
            if (rlen == 1 && logk == 0) continue;

            bool drop = true;
            for (int k = 0; k < blen; k++) {
                if (first_nonzero(exps[blocks[i][k]][j][logk], schop, 2 * exorder) != -1) {
                    drop = false;
                    break;
                }
            }
            if (!drop) continue;

            if (logk == 0) {
                for (int k = 0; k < blen; k++) {
                    exps[blocks[i][k]].erase(exps[blocks[i][k]].begin() + j);
                    behs[blocks[i][k]].erase(behs[blocks[i][k]].begin() + j);
                }
                block_beh[i].erase(block_beh[i].begin() + j);
                j--;
                rlen--;
            } else {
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
        for (size_t j = 0; j < exps[i].size(); j++) {
            for (size_t k = 0; k < exps[i][j].size(); k++) {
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
            seg_run = run_interval(run[0], run.back(), Method::All);
        } else if (method == 2) {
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
        // Phase-2 C4 bugfix: upstream omitted method == 2 here, silently skipping seg_run!
        regular_run(seg_run, bc);
    };

    mhandler << "Solving around zero last..." << std::endl;
    singular_expansion("0", run.back(), bc, series);

    return pick_zero(series);
}

} // namespace desolver
