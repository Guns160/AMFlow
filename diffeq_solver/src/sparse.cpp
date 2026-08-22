#include "sparse.hpp"

namespace desolver {

////////////////////// LINEAR SOLVER ////////////////////////

void ensure_full_rank(Mat<Complex>& matrix) {
    if (matrix.empty()) return;
    int n = matrix.size();
    int m = matrix[0].size();
    int workpre = matrix[0][0].precision();
    Real chop = compare_chop(workpre);

    int vars = m - 1; // last column is the constant term

    for (int col = 0; col < vars; col++) {
        // Find the row with the largest element in this column (among rows col..n-1)
        int max_row = col;
        for (int k = col + 1; k < n; k++) {
            if (abs(matrix[k][col]) > abs(matrix[max_row][col])) {
                max_row = k;
            }
        }

        if (abs(matrix[max_row][col]) < chop) {
            throw std::runtime_error("System does not have full rank: no pivot in column " + std::to_string(col));
        }

        // Swap pivot row into position
        if (max_row != col) {
            swap(matrix[col], matrix[max_row]);
        }
        
        // Normalize the pivot row
        Complex pivot = matrix[col][col];
        for (int j = col; j < m; j++) matrix[col][j] /= pivot;
        
        // Eliminate other rows
        for (int i = col + 1; i < n; i++) {
            if (abs(matrix[i][col]) > chop) {
                Complex factor = matrix[i][col];
                for (int j = col; j < m; j++) {
                    matrix[i][j] -= factor * matrix[col][j];
                }
            }
        }
    }
}

void row_reduce(Mat<Complex>& matrix) {
    int n = matrix.size();
    int m = matrix[0].size();
    int workpre = matrix[0][0].precision();
    Real chop = compare_chop(workpre);

    // forward elimination
    for (int col = 0, row = 0; col < m && row < n; col++) {
        // Partial pivoting: find the row with the largest element in current column
        int max_row = row;
        for (int k = row + 1; k < n; k++) {
            if (abs(matrix[k][col]) > abs(matrix[max_row][col])) {
                max_row = k;
            }
        }
        
        // If the maximum element is zero, column is all zeros - skip
        if (abs(matrix[max_row][col]) < chop) continue;
        
        // Swap the current row with the max row
        swap(matrix[row], matrix[max_row]);
        
        // Normalize the pivot row
        Complex pivot = matrix[row][col];
        for (int j = col; j < m; j++) matrix[row][j] /= pivot;
        
        // Eliminate other rows
        for (int i = row + 1; i < n; i++) {
            if (abs(matrix[i][col]) > chop) {
                Complex factor = matrix[i][col];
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
            if (abs(matrix[i][j]) > chop) {
                pivot = j;
                break;
            }
        }
        if (pivot == -1) continue; // skip the row

        // eliminate the pivot in the rows above
        for (int k = i - 1; k >= 0; k--) {
            if (abs(matrix[k][pivot]) > chop) {
                Complex factor = matrix[k][pivot];
                for (int j = pivot; j < m; j++) {
                    matrix[k][j] -= factor * matrix[i][j];
                }
            }
        }
    }

    return;
}

int solve_matrix(const Mat<Complex>& matrix, std::vector<Complex>& sol, const Real& tolerance) {
    if (matrix.empty()) return 0;
    int n = matrix.size();
    int m = matrix[0].size();
    int workpre = matrix[0][0].precision();
    Real chop = compare_chop(workpre);

    sol.clear();
    sol.reserve(n);

    // determine if the system has 0, 1, or infinite solutions
    int vars = m - 1;
    int rank = 0;

    for (int i = 0; i < n; i++) {
        bool all_zero = true;
        for (int j = 0; j < vars; j++) {
            if (abs(matrix[i][j]) > chop) {
                all_zero = false;
                break;
            }
        }

        if (all_zero) {
            if (abs(matrix[i][m - 1]) > tolerance) {
                // no solution - inconsistent system
                return 1;
            } 
        } else {
            rank++;
        }
    }

    if (rank == vars) {
        // unique solution
        for (int i = 0; i < n; i++) {
            sol.push_back(matrix[i][m - 1]);
        }
        return 0;
    } else {
        // infinite solutions
        return 2;
    }
}


////////////////////// SPARSE SOLVER ////////////////////////

// split system into dependent (has var) and independent equations
static void split_system(std::vector<Eq>& eqs, std::vector<int>& system, int var, std::vector<int>& dep, std::vector<int>& indep) {
    dep.clear();
    indep.clear();

    for (int i : system) {
        // if eqs[i] has key var
        if (eqs[i].find(var) != eqs[i].end()) {
            dep.push_back(i);
        } else {
            indep.push_back(i);
        }
    }

    return;
}

// multiply eqs[eq] by scalar
static void scalar_sparse(std::vector<Eq>& eqs, int eq, Complex scalar, Real& chop) {
    for (auto& [var, coeff] : eqs[eq]) coeff *= scalar;
    for (auto it = eqs[eq].begin(); it != eqs[eq].end(); ) {
        if (abs(it->second) < chop && it->first != -1) {
            it = eqs[eq].erase(it); // erase returns the next iterator
        } else {
            ++it;
        }
    }
    return;
}

// add eqs[eq1]*scalar to eqs[eq2]
static void plus_sparse(std::vector<Eq>& eqs, int eq1, int eq2, Complex scalar, Real& chop) {
    if (abs(scalar) < chop) return;
    // loop through eqs[eq1], calculate eqs[eq2][var] += scalar * eqs[eq1][var], if eqs[eq2][var] is zero, erase it from eqs[eq2]
    for (auto it = eqs[eq1].begin(); it != eqs[eq1].end(); ++it) {
        eqs[eq2][it->first] += scalar * it->second;

        if (abs(eqs[eq2][it->first]) < chop && it->first != -1) eqs[eq2].erase(it->first);
    }

    return;
}

static void forward_sparse_gaussian(std::vector<Eq>& eqs, std::vector<int>& system, std::vector<int>& vars, std::vector<int>& relation, Real& chop) {
    relation.clear();

    for (int i = 0; i < vars.size(); i++) {
        std::vector<int> dep;
        std::vector<int> indep;
        split_system(eqs, system, vars[i], dep, indep);
        if (dep.size() == 0) continue;
        
        // pivoting, suppose leading is non-zero
        Complex leading = eqs[dep[0]][vars[i]];
        int pos = 0;
        for (int j = 1; j < dep.size(); j++) {
            if (abs(leading) < abs(eqs[dep[j]][vars[i]])) {
                leading = eqs[dep[j]][vars[i]];
                pos = j;
            }
        }
        scalar_sparse(eqs, dep[pos], 1 / leading, chop);

        for (int j = 0; j < dep.size(); j++) {
            if (j == pos) continue;
            plus_sparse(eqs, dep[pos], dep[j], -eqs[dep[j]][vars[i]], chop);
        }
        
        relation.push_back(dep[pos]);
        // erase dep[pos] from system
        system.erase(std::remove(system.begin(), system.end(), dep[pos]), system.end());
    }

    return;
}


void sparse_gaussian(std::vector<Eq>& eqs, std::vector<Complex>& nh, int blen, int len, std::vector<int>& relation, 
    std::vector<int>& system, Real& chop) {

    // Note: we do not append in determine_boudary_order since nh[i] == 0
    //       we never chop eq[-1], and since we never append -1 to relations, we are safe
    
    // append nh to eqs
    for (int i = 0; i < eqs.size(); i++) {
        if (nh[i] != 0) eqs[i][-1] = nh[i];
    }

    relation.clear();
    system.clear();

    int n = len / blen;
    for (int i = n - 1; i >= 0; i--) {
        std::vector<int> vars;
        std::vector<int> rset;

        // caution: vars and systems should be in reverse order
        // additional variables seems to relate to nh terms in the original code, does not append to system here
        for (int j = blen - 1; j >= 0; j--) {
            vars.push_back(i * blen + j);
            system.push_back(i * blen + j);
        }

        // perform sparse gaussian elimination on eqs
        forward_sparse_gaussian(eqs, system, vars, rset, chop);
        // append rset to relation
        relation.insert(relation.end(), rset.begin(), rset.end());
    }

    return;
}

} // namespace desolver
