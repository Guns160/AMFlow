#ifndef SPARSE_HPP
#define SPARSE_HPP

#include <map>

#include "utils.hpp"

namespace desolver {

// store a sparse equation where int is the index of the variable and Complex is the coefficient
// the map is sorted by the key in descending order
using Eq = std::map<int, Complex, std::greater<int>>;

// reorder the linear system such that leading rows are sufficient to solve it
void ensure_full_rank(Mat<Complex>& matrix);
// performs row reduction on a matrix of Complex to RREF
void row_reduce(Mat<Complex>& matrix);
// solve a linear system from matrix in RREF form
// solution is stored in sol parameter
// return error code: 0 = no error, 1 = inconsistent system, 2 = infinite solutions
int solve_matrix(const Mat<Complex>& matrix, std::vector<Complex>& sol, const Real& tolerance);

// perform sparse gaussian elimination on a system of equations eqs, where non-homogeneous terms nh are added as the last variable
// return the relation and the residue (reduced system) as index of the equations
// residue are additional constraints. residue are not checked for now
void sparse_gaussian(std::vector<Eq>& eqs, std::vector<Complex>& nh, int blen, int len, std::vector<int>& relation, 
    std::vector<int>& system, Real& chop);

} // namespace desolver

#endif // SPARSE_HPP