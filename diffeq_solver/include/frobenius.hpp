#ifndef FROBENIUS_HPP
#define FROBENIUS_HPP

#include "polylt.hpp"

namespace desolver {

// solve the block asymptotic behaviors from block matrix Mtilde
bool behavior_from_matrix(std::vector<std::pair<PolyRat, std::vector<Region>>>& eqs_sol, std::vector<Region>& behavior, 
    Mat<PolyLt>& matrix, int ratpre);

// transpose a matrix of PolyLts
void transpose_poly(Mat<PolyLt>& matrix);
// performs row reduction on a matrix of PolyLts or Complex to RREF
void row_reduce(Mat<PolyLt>& matrix);
// find the nullspace of the matrix
std::vector<std::vector<PolyLt>> nullspace_poly(Mat<PolyLt>& matrix);

// get the leading coefficients bi from nullspace polys ci, return false if poincare rank > 0. bi are chopped and normalized
// pick the ci that give the lowest order of the indicial equation, should comes from the first non-pivoting column
bool get_bi(std::vector<std::vector<PolyLt>>& ci, std::vector<Complex>& bi);
// construct the indicial equation from bi, modify bi in place
void indicial_equation(std::vector<Complex>& bi);
// convert solution to behavior, return true if successfully fit behavior
// the original code does not sum logs belong to the same root, confusing
void sol_behavior(std::vector<Region>& sol, std::vector<Region>& beh);


// merge behaviors w/out resonance, here we use max instead of total, as in frobenius. desolver is more conservative
std::vector<Region> merge_behavior(const std::vector<std::vector<Region>>& behs, bool resonance = false, bool filter = false);
// remove negative powers and logs from taylor region
void filter_taylor(std::vector<Region>& behs);

} // namespace desolver

#endif // FROBENIUS_HPP