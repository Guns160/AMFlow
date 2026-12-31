#include "sparse.hpp"

namespace desolver {

////////////////////// LINEAR SOLVER ////////////////////////

void ensure_full_rank(Mat<Complex>& matrix) {
    if (matrix.empty()) return;
    int n = static_cast<int>(matrix.size());
    int m = static_cast<int>(matrix[0].size());
    int workpre = matrix[0][0].precision();
    Real chop = compare_chop(workpre);
    const mpfr_exp_t chop_exp = real_get_exp(chop);
    const mpfr_prec_t bits = mpc_prec_bits(matrix[0][0]);
    auto& sc = thread_mpc_scratch(bits);

    int vars = m - 1; // last column is the constant term
    Complex inv_pivot(0, 0, workpre);
    Complex factor(0, 0, workpre);

    for (int col = 0; col < vars; col++) {
        int max_row = col;
        for (int k = col + 1; k < n; k++) {
            if (fast_abs_gt(matrix[k][col], matrix[max_row][col])) {
                max_row = k;
            }
        }

        if (fast_lt_chop(matrix[max_row][col], chop, chop_exp)) {
            throw std::runtime_error("System does not have full rank: no pivot in column " + std::to_string(col));
        }

        if (max_row != col) {
            std::swap(matrix[col], matrix[max_row]);
        }

        mpc_inv_into(inv_pivot, matrix[col][col]);
        mpc_set_ui(matrix[col][col].backend().data(), 1UL, MPC_RNDNN);
        for (int j = col + 1; j < m; j++) {
            mpc_mul_inplace(matrix[col][j], inv_pivot);
        }

        for (int i = col + 1; i < n; i++) {
            if (!fast_lt_chop(matrix[i][col], chop, chop_exp)) {
                factor = matrix[i][col];
                mpc_set_zero_exact(matrix[i][col]);
                for (int j = col + 1; j < m; j++) {
                    mpc_mul_sub_inplace(matrix[i][j], factor, matrix[col][j], sc.t1);
                }
            }
        }
    }
}

void row_reduce(Mat<Complex>& matrix) {
    if (matrix.empty()) return;
    int n = static_cast<int>(matrix.size());
    int m = static_cast<int>(matrix[0].size());
    int workpre = matrix[0][0].precision();
    Real chop = compare_chop(workpre);
    const mpfr_exp_t chop_exp = real_get_exp(chop);
    const mpfr_prec_t bits = mpc_prec_bits(matrix[0][0]);
    auto& sc = thread_mpc_scratch(bits);

    Complex inv_pivot(0, 0, workpre);
    Complex factor(0, 0, workpre);
    std::vector<int> row_pivot(n, -1);

    // forward elimination
    for (int col = 0, row = 0; col < m && row < n; col++) {
        int max_row = row;
        for (int k = row + 1; k < n; k++) {
            if (fast_abs_gt(matrix[k][col], matrix[max_row][col])) {
                max_row = k;
            }
        }

        if (fast_lt_chop(matrix[max_row][col], chop, chop_exp)) continue;

        if (max_row != row) std::swap(matrix[row], matrix[max_row]);
        row_pivot[row] = col;

        mpc_inv_into(inv_pivot, matrix[row][col]);
        mpc_set_ui(matrix[row][col].backend().data(), 1UL, MPC_RNDNN);
        for (int j = col + 1; j < m; j++) {
            mpc_mul_inplace(matrix[row][j], inv_pivot);
        }

        for (int i = row + 1; i < n; i++) {
            if (!fast_lt_chop(matrix[i][col], chop, chop_exp)) {
                factor = matrix[i][col];
                mpc_set_zero_exact(matrix[i][col]);
                for (int j = col + 1; j < m; j++) {
                    mpc_mul_sub_inplace(matrix[i][j], factor, matrix[row][j], sc.t1);
                }
            }
        }
        row++;
    }

    // back substitution to get the matrix in RREF
    for (int i = n - 1; i >= 0; i--) {
        int pivot = row_pivot[i];
        if (pivot == -1) continue;

        for (int k = i - 1; k >= 0; k--) {
            if (!fast_lt_chop(matrix[k][pivot], chop, chop_exp)) {
                factor = matrix[k][pivot];
                mpc_set_zero_exact(matrix[k][pivot]);
                for (int j = pivot + 1; j < m; j++) {
                    mpc_mul_sub_inplace(matrix[k][j], factor, matrix[i][j], sc.t1);
                }
            }
        }
    }
}

int solve_matrix(const Mat<Complex>& matrix, std::vector<Complex>& sol, const Real& tolerance) {
    if (matrix.empty()) return 0;
    int n = static_cast<int>(matrix.size());
    int m = static_cast<int>(matrix[0].size());
    int workpre = matrix[0][0].precision();
    Real chop = compare_chop(workpre);
    const mpfr_exp_t chop_exp = real_get_exp(chop);
    const mpfr_exp_t tol_exp = real_get_exp(tolerance);

    sol.clear();
    sol.reserve(n);

    int vars = m - 1;
    int rank = 0;

    for (int i = 0; i < n; i++) {
        bool all_zero = true;
        for (int j = 0; j < vars; j++) {
            if (!fast_lt_chop(matrix[i][j], chop, chop_exp)) {
                all_zero = false;
                break;
            }
        }

        if (all_zero) {
            if (!fast_lt_chop(matrix[i][m - 1], tolerance, tol_exp)) {
                return 1;
            }
        } else {
            rank++;
        }
    }

    if (rank == vars) {
        for (int i = 0; i < n; i++) {
            sol.push_back(matrix[i][m - 1]);
        }
        return 0;
    }
    return 2;
}


////////////////////// SPARSE SOLVER (Phase-2 C1: Flat-Vector + O(1) Lead-Bucket) ////////////////////////

static inline void scalar_sparse_flat(Eq& eq, const Complex& inv_lead, const Real& chop, mpfr_exp_t chop_exp) {
    auto& e = eq.entries;
    if (e.empty()) return;
    // Leading entry becomes exact 1
    mpc_set_ui(e[0].second.backend().data(), 1UL, MPC_RNDNN);
    size_t keep = 1;
    for (size_t i = 1; i < e.size(); ++i) {
        mpc_mul_inplace(e[i].second, inv_lead);
        if (e[i].first == -1 || !fast_lt_chop(e[i].second, chop, chop_exp)) {
            if (keep != i) e[keep] = std::move(e[i]);
            ++keep;
        }
    }
    e.resize(keep);
}

// Linear two-pointer merge: eq2 = eq2 + scalar * eq1 (both strictly descending by key).
// Leading key eq1[0].first is eliminated from eq2 directly (zero allocation via reusable scratch).
static inline void plus_sparse_flat(
    const Eq& pivot_eq,
    Eq& target_eq,
    const Complex& scalar,
    const Real& chop,
    mpfr_exp_t chop_exp,
    std::vector<Eq::Entry>& scratch,
    mpc_t tmp
) {
    if (fast_lt_chop(scalar, chop, chop_exp)) return;

    const auto& p = pivot_eq.entries;
    auto& t = target_eq.entries;
    scratch.clear();
    if (scratch.capacity() < p.size() + t.size()) {
        scratch.reserve(p.size() + t.size());
    }

    // Skip index 0 of both (they cancel identically at the pivot variable!)
    size_t ip = 1;
    size_t it = 1;
    const size_t np = p.size();
    const size_t nt = t.size();
    const int wp = scalar.precision();

    while (ip < np && it < nt) {
        const int kp = p[ip].first;
        const int kt = t[it].first;
        if (kp == kt) {
            mpc_mul_add_inplace(t[it].second, scalar, p[ip].second, tmp);
            if (kt == -1 || !fast_lt_chop(t[it].second, chop, chop_exp)) {
                scratch.emplace_back(kt, std::move(t[it].second));
            }
            ++ip;
            ++it;
        } else if (kt > kp) {
            scratch.emplace_back(kt, std::move(t[it].second));
            ++it;
        } else {
            Complex prod(0, 0, wp);
            mpc_mul_fast_noalias(prod.backend().data(), scalar.backend().data(), p[ip].second.backend().data());
            if (kp == -1 || !fast_lt_chop(prod, chop, chop_exp)) {
                scratch.emplace_back(kp, std::move(prod));
            }
            ++ip;
        }
    }
    while (it < nt) {
        scratch.emplace_back(t[it].first, std::move(t[it].second));
        ++it;
    }
    while (ip < np) {
        const int kp = p[ip].first;
        Complex prod(0, 0, wp);
        mpc_mul_fast_noalias(prod.backend().data(), scalar.backend().data(), p[ip].second.backend().data());
        if (kp == -1 || !fast_lt_chop(prod, chop, chop_exp)) {
            scratch.emplace_back(kp, std::move(prod));
        }
        ++ip;
    }

    t.swap(scratch);
}

void sparse_gaussian(std::vector<Eq>& eqs, std::vector<Complex>& nh, int blen, int len, std::vector<int>& relation,
    std::vector<int>& system, Real& chop) {

    const mpfr_exp_t chop_exp = real_get_exp(chop);
    const int wp = (!nh.empty()) ? nh[0].precision() : Complex::thread_default_precision();
    const mpfr_prec_t bits = (!nh.empty()) ? mpc_prec_bits(nh[0]) : mpfr_prec_t(wp * 4 + 64);
    auto& sc = thread_mpc_scratch(bits);

    // Append non-homogeneous RHS terms (key -1 is always smallest -> back of sorted entries)
    for (size_t i = 0; i < eqs.size(); i++) {
        if (!mpc_is_exact_zero(nh[i])) {
            eqs[i].set_rhs(nh[i]);
        }
    }

    relation.clear();
    relation.reserve(len);
    system.clear();

    // O(1) leading-variable bucket index: because gen_homo_eqs only puts keys <= row_index
    // and we eliminate variables strictly descending (len-1 .. 0), any active row touching
    // variable `var` MUST have `entries[0].first == var`.
    std::vector<std::vector<int>> lead_buckets(len);
    std::vector<int> dep;
    std::vector<Eq::Entry> scratch;
    scratch.reserve(128);

    Complex inv_lead(0, 0, wp);
    Complex neg_factor(0, 0, wp);

    int n = len / blen;
    for (int block_idx = n - 1; block_idx >= 0; block_idx--) {
        // Insert the blen new rows for this block into their leading-key bucket
        for (int j = blen - 1; j >= 0; j--) {
            int row_id = block_idx * blen + j;
            if (!eqs[row_id].empty() && eqs[row_id].entries[0].first >= 0) {
                int lead_k = eqs[row_id].entries[0].first;
                lead_buckets[lead_k].push_back(row_id);
            } else if (!eqs[row_id].empty()) {
                system.push_back(row_id);
            }
        }

        // Eliminate variables block_idx*blen + (blen-1 .. 0) in descending order
        for (int j = blen - 1; j >= 0; j--) {
            int var = block_idx * blen + j;
            dep.clear();
            dep.swap(lead_buckets[var]);
            if (dep.empty()) continue;

            // Partial pivoting: select row in dep with largest |leading coeff|
            int pos = 0;
            const Complex* best_lead = &eqs[dep[0]].entries[0].second;
            for (size_t k = 1; k < dep.size(); k++) {
                const Complex& cand = eqs[dep[k]].entries[0].second;
                if (fast_abs_gt(cand, *best_lead)) {
                    best_lead = &cand;
                    pos = static_cast<int>(k);
                }
            }

            const int pivot_row = dep[pos];
            mpc_inv_into(inv_lead, *best_lead);
            scalar_sparse_flat(eqs[pivot_row], inv_lead, chop, chop_exp);
            relation.push_back(pivot_row);

            // Eliminate `var` from all other rows in dep and re-bucket by their new leading key
            for (size_t k = 0; k < dep.size(); k++) {
                if (static_cast<int>(k) == pos) continue;
                const int target_row = dep[k];
                mpc_neg(neg_factor.backend().data(), eqs[target_row].entries[0].second.backend().data(), MPC_RNDNN);
                plus_sparse_flat(eqs[pivot_row], eqs[target_row], neg_factor, chop, chop_exp, scratch, sc.t1);

                if (!eqs[target_row].empty()) {
                    const int new_lead = eqs[target_row].entries[0].first;
                    if (new_lead >= 0) {
                        lead_buckets[new_lead].push_back(target_row);
                    } else {
                        system.push_back(target_row);
                    }
                }
            }
        }
    }

    // Collect any remaining uneliminated rows into system (residue)
    for (int v = len - 1; v >= 0; --v) {
        for (int r : lead_buckets[v]) system.push_back(r);
    }
}

} // namespace desolver
