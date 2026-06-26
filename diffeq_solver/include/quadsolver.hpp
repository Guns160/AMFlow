#ifndef QUADSOLVER_HPP
#define QUADSOLVER_HPP

#include "diffeq.hpp"

namespace desolver {

#ifdef QUAD
// d[x] D[f[x],x] == A[x] f[x] + B[x] g[x]
// differentail equation class
class QuadSolver : public DiffEq {
    // dx, ax, bn, bd at x0 in complex form
    std::vector<std::vector<QuadC>> dx;
    std::vector<Mat<std::vector<QuadC>>> ax;
    std::vector<Mat<std::vector<QuadC>>> bn;
    std::vector<Mat<std::vector<QuadC>>> bd;
    std::vector<Mat<int>> exponent;  // number of leading zeros in bd

public:
    // default constructor
    QuadSolver() {};
    // constructor for creating the differential equation from a matrix of strings, with rational number rules
    QuadSolver(const Mat<std::string>& matrix, const std::unordered_map<std::string, Rational> rules,
        const std::string var, int workpre, int order) : DiffEq() {
            parse_matrix(matrix, rules, var, workpre, order);
            init();
        };
    // constructor for creating the differential equation from a matrix of strings, with complex rational number rules
    QuadSolver(const Mat<std::string>& matrix, const std::unordered_map<std::string, ComRat> rules,
        const std::string var, int workpre, int order) : DiffEq() {
        parse_matrix(matrix, rules, var, workpre, order);
        init();
        };

    // perform expansion at a regular point x1 with boundary condition bc at x1
    void regular_expansion(QuadC x1, std::vector<QuadC>& bc, std::vector<std::vector<QuadC>>& exps);
    // regular running from run[0] to run.back()
    void regular_run(std::vector<QuadC>& run, std::vector<QuadC>& bc);

private:
    // resize the members to correct size
    void init();
    // translate the matrix from x0 to x1
    void matrix_translation(QuadC x1);
    // construct non-homogeneous terms for the i-th block, only used for regular points
    std::vector<std::vector<QuadC>> map_rational_expansion(int index, std::vector<std::vector<QuadC>>& exps);
};
#endif

} // namespace desolver

#endif // QUADSOLVER_HPP