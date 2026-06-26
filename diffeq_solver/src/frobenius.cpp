#include "frobenius.hpp"


namespace desolver {

////////////////////// FROBENIUS METHOD COMPLEX ////////////////////////

bool behavior_from_matrix(std::vector<std::pair<PolyRat, std::vector<Region>>>& eqs_sol, std::vector<Region>& behavior, 
    Mat<PolyLt>& Mtilde, int ratpre) {

    std::vector<Complex> bi;
{
    ScopedTimer timer("Mtilde_reduce", 3);
    transpose_poly(Mtilde);
    row_reduce(Mtilde);
    std::vector<std::vector<PolyLt>> nullspace = nullspace_poly(Mtilde);
    
    bool ret = get_bi(nullspace, bi);
    if (!ret) return false;
    indicial_equation(bi);
}

    PolyRat bi_rat(bi.size(), 0);
    for (int i = 0; i < bi.size(); i++) {
        bool ret = rationalize(bi[i], bi_rat[i], ratpre);
        if (!ret) return false;
    }

    // look up in eqs_sol
    for (int i = 0; i < eqs_sol.size(); i++) {
        if (eqs_sol[i].first == bi_rat) {
            behavior = eqs_sol[i].second;
            return true;
        }
    }

    std::vector<std::pair<Complex, int>> roots;
{
    ScopedTimer timer("call_mps_mpsolve", 3);
    call_mps_mpsolve(bi_rat, roots, ratpre);
}

    std::vector<Region> sol;
    sol.resize(roots.size());
    for (int i = 0; i < roots.size(); i++) {
        int ret = rationalize(roots[i].first, sol[i].first, ratpre);
        if (ret == 0) return false;
        sol[i].second = roots[i].second;
    }

    sol_behavior(sol, behavior);
    eqs_sol.emplace_back(bi_rat, behavior);
    return true;
}


// Matrix operations implementations
void transpose_poly(Mat<PolyLt>& matrix) {
    int n = matrix.size();
    int m = matrix[0].size();

    Mat<PolyLt> transposed(m, std::vector<PolyLt>(n));
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < m; j++) {
            transposed[j][i] = matrix[i][j];
        }
    }
    matrix = transposed;

    return ;
}

void row_reduce(Mat<PolyLt>& matrix) {
    int n = matrix.size();
    int m = matrix[0].size();
    int len = matrix[0][0].coeffs.size();
    PolyLt zero(Complex(0), len);
    PolyLt one(Complex(1), len);

    // forward elimination
    for (int col = 0, row = 0; col < m && row < n; col++) {
        // Partial pivoting: find the row with the largest element in current column
        int max_row = row;
        for (int k = row + 1; k < n; k++) {
            if (abs(matrix[k][col]) > abs(matrix[max_row][col])) {
                max_row = k;
            }
        }
        
        // If the element is zero, column is all zeros - skip
        if (matrix[max_row][col] == zero) continue;
        
        // Swap the current row with the max row
        std::swap(matrix[row], matrix[max_row]);
        
        // Normalize the pivot row
        PolyLt pivot = matrix[row][col];
        matrix[row][col] = one;
        for (int j = col + 1; j < m; j++) matrix[row][j] /= pivot;
        
        // Eliminate other rows
        for (int i = row + 1; i < n; i++) {
            if (matrix[i][col] != zero) {
                PolyLt factor = matrix[i][col];
                for (int j = col; j < m; j++) {
                    matrix[i][j] -= factor * matrix[row][j];
                }
            }
        }

        row++;
    }

    // back substitution to get the matrix in RREF
    for (int i = n - 1; i >= 0; i--) {
        // if the row has no pivot
        int pivot = -1; 
        for (int j = 0; j < m; j++) {
            if (matrix[i][j] != zero) {
                pivot = j;
                break;
            }
        }
        if (pivot == -1) continue; // skip the row

        // eliminate the pivot in the rows above
        for (int k = i - 1; k >= 0; k--) {
            if (matrix[k][pivot] != zero) {
                PolyLt factor = matrix[k][pivot];
                for (int j = pivot; j < m; j++) {
                    matrix[k][j] -= factor * matrix[i][j];
                }
            }
        }
    }
}

std::vector<std::vector<PolyLt>> nullspace_poly(Mat<PolyLt>& matrix) {
    if (matrix.empty()) return {};

    int rows = matrix.size();
    int cols = matrix[0].size();
    int len = matrix[0][0].coeffs.size();
    PolyLt zero(Complex(0), len);
    PolyLt one(Complex(1), len);
    
    // Find pivot columns (columns with leading 1s in RREF)
    std::vector<int> pivot_cols;
    std::vector<bool> is_pivot_col(cols, false);
    
    // assuming either 1 or 0 in the leading position
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (matrix[i][j] == one) { // Found a leading 1
                pivot_cols.push_back(j);
                is_pivot_col[j] = true;
                break; // Move to next row
            }
        }
    }
    
    // Find free variables (non-pivot columns)
    std::vector<int> free_vars;
    for (int j = 0; j < cols; j++) {
        if (!is_pivot_col[j]) free_vars.push_back(j);
    }
    
    // If no free variables, nullspace is trivial
    if (free_vars.empty()) return {};
    
    // For each free variable, create a nullspace vector
    std::vector<std::vector<PolyLt>> nullspace_basis;
    
    for (int free_col : free_vars) {
        std::vector<PolyLt> basis_vec(cols, zero);
        basis_vec[free_col] = one; // Set the free variable to 1
        
        // Fill in the dependent variables
        int pivot_idx = 0;
        for (int row = 0; row < rows && pivot_idx < pivot_cols.size(); row++) {
            int pivot_col = pivot_cols[pivot_idx];
            if (matrix[row][pivot_col] == one) { // Found pivot
                basis_vec[pivot_col] = -matrix[row][free_col];
                pivot_idx++;
            }
        }
        
        nullspace_basis.push_back(basis_vec);
    }
    
    return nullspace_basis;
}


bool get_bi(std::vector<std::vector<PolyLt>>& ci, std::vector<Complex>& bi) {
    std::vector<PolyLt> basis = ci[0];
    bi.clear();
    PolyLt zero(Complex(0));
    Real chop = PolyLt::chop;

    // find the first non_zero LtPoly in basis in reverse order
    int pos = basis.size() - 1;
    while (pos >= 0 && basis[pos] == zero) pos--;

    // no non-zero LtPoly found
    if (pos == -1) return false;
    
    for (int i = pos; i >= 0; i--) {
        if (basis[i].lt + pos - i < 0) {
            return false;
        } else if (basis[i].lt + pos - i == 0) {
            bi.push_back(basis[i].coeffs[0]);
        } else {
            bi.push_back(Complex(0));
        }
    }
    // normalize bi
    for (int i = 0; i < bi.size(); i++) bi[i] /= bi[0];
    
    return true;
}

void indicial_equation(std::vector<Complex>& bi) {
    int len = bi.size();

    std::vector<std::vector<Complex>> coes(len);
    coes[len - 1] = std::vector<Complex>{Complex(1)};
    for (int i = len - 2; i >= 0; i--) {
        coes[i] = poly_multiply(coes[i + 1], std::vector<Complex>{Complex(i - len + 2), Complex(1)});
    }
    std::vector<Complex> res(bi.size(), Complex(0));

    for (int i = 0; i < len; i++) {
        poly_times(coes[i], bi[i]);
        res = poly_add(res, coes[i]);
    }

    // rebind bi to res
    bi = res;
    return ;
}

void sol_behavior(std::vector<Region>& sol, std::vector<Region>& behavior) {
    behavior.clear();
    for (int i = 0; i < sol.size(); i++) {
        // if the fractional part of sol[i].first coincides with any of beh[j].first, then beh[j].first is the min of sol[i].first
        // beh[j].second is the sum of beh[j].seocnd and sol[i].second - 1
        bool found = false;
        for (int j = 0; j < behavior.size(); j++) {
            Rational differ = sol[i].first - behavior[j].first;
            if (is_integer(differ)) {
                behavior[j].first = differ > 0 ? behavior[j].first : sol[i].first;
                behavior[j].second += sol[i].second - 1;
                found = true;
                break;
            }
        }
        if (!found) behavior.push_back({sol[i].first, sol[i].second - 1});
    }

    return ;
}


std::vector<Region> merge_behavior(const std::vector<std::vector<Region>>& behs, bool resonance, bool filter) {
    std::vector<Region> merged;
    if (behs.size() == 0) return merged;

    merged.push_back(behs[0][0]);
    for (int i = 0; i < behs.size(); i++) {
        for (int j = 0; j < behs[i].size(); j++) {
            if (i == 0 && j == 0) continue;

            bool found = false;
            for (int k = 0; k < merged.size(); k++) {
                Rational differ = merged[k].first - behs[i][j].first;
                if (is_integer(differ)) {
                    found = true;
                    merged[k].first = differ > 0 ? behs[i][j].first : merged[k].first;
                    merged[k].second = std::max(merged[k].second, behs[i][j].second);
                    
                    if (resonance) {
                        merged[k].second += 1;
                    }
                    break;
                }
            }
            if (!found) merged.push_back({behs[i][j].first, behs[i][j].second});
        }
    }
    if (filter) filter_taylor(merged);
    return merged;
}

// Note: this function may cause trouble, so always disabled for now
//       because this taylor condition requires the boundary condition to reach enough precision
//       otherwise result will not have enough precision and it will cause spurious finalmat drop
void filter_taylor(std::vector<Region>& behs) {
    for (auto& factor : behs) {
        if (is_integer(factor.first)) {
            factor.first = 0;
            factor.second = 0;
            break;
        }
    }
    return ;
}

} // namespace desolver
