#ifndef MPSOLVER_HPP
#define MPSOLVER_HPP

#include "diffeq.hpp"

namespace desolver {

// d[x] D[f[x],x] == A[x] f[x] + B[x] g[x]
// differentail equation class
class MPSolver : public DiffEq {
    // dx, ax, bn, bd at x0 in complex form
    std::vector<Poly> dx;
    std::vector<Mat<Poly>> ax;
    std::vector<Mat<Poly>> bn;
    std::vector<Mat<Poly>> bd;
    std::vector<Mat<int>> exponent;  // number of leading zeros in bd
    // Exact valuations after inversion; never infer these from floating cutoffs.
    bool infinity_exact_orders = false;
    std::vector<int> infinity_dx_orders;
    std::vector<Mat<int>> infinity_bd_orders;
    // powers of scales for each block
    std::vector<std::vector<Complex>> scale;
    // Phase-2 C2: precomputed nonzero (k) adjacency per block row for ax and bn (eliminates zero-entry inner loops)
    std::vector<std::vector<std::vector<int>>> ax_nz;
    std::vector<std::vector<std::vector<int>>> bn_nz;
    // Shared-denominator groups: bd_groups[block][row] = list of groups of k-indices sharing identical bd0!
    std::vector<std::vector<std::vector<std::vector<int>>>> bd_groups;
    // Topological level sets of independent blocks for safe DAG-level OpenMP parallelism
    std::vector<std::vector<int>> block_levels;

public:
    // default constructor
    MPSolver() {};
    // constructor for creating the differential equation from a matrix of strings, with rational number rules
    MPSolver(const Mat<std::string>& matrix, const std::unordered_map<std::string, Rational> rules, 
        const std::string var, int workpre, int order) : DiffEq(matrix, rules, var, workpre, order) {
        init(); 
        }
    // constructor for creating the differential equation from a matrix of strings, with complex rational number rules
    MPSolver(const Mat<std::string>& matrix, const std::unordered_map<std::string, ComRat> rules, 
        const std::string var, int workpre, int order): DiffEq(matrix, rules, var, workpre, order) {
        init(); 
    }

    // perform expansion at a regular point x1 with boundary condition bc at x1
    void regular_expansion(Complex x1, std::vector<Complex>& bc, RegSer& res);
    // regular running from run[0] to run.back()
    void regular_run(std::vector<Complex>& run, std::vector<Complex>& bc);

    // perform expansion at a regular point x1 with boundary condition bc at x2, matching approach
    void regular_expansion(Complex x1, Complex x2, std::vector<Complex>& bc, RegSer& res);
    // regular running for multiple segments with boundary conditions.
    void regular_run(std::vector<Interval>& segments, std::vector<Complex>& bc);

    // find the behavior of blocks[index], consider integrals seperately, use Complex numbers
    std::vector<std::vector<Region>> find_pow_log(int index, std::string x1_s);
    // find the behavior of DE at x1 for each integral
    std::vector<std::vector<Region>> find_behavior(std::string x1_s = "0");
    // perform expansion at a singular point x1 with boundary condition bc at x2
    void singular_expansion(std::string x1_s, Complex x2, std::vector<Complex>& bc, AsySer& res);

    // determine the boundary order from patterns
    std::vector<std::vector<int>> determine_boundary_order(std::string x1_s, std::vector<std::vector<Rational>>& patterns);
    // perform expansion with boundary condition patterns
    void singular_expansion(std::string x1_s, std::vector<Rational>& patterns, Mat<BCSslim>& bcs, AsySer& res) ;
    // determine input order ffor singular_general
    std::vector<std::string> determine_input_order(std::string x1_s);
    // perform expansion at singular point x1 with general asymptotic boundary conditions
    void singular_expansion(std::string x1_s, std::vector<Rational>& patterns, Mat<BCS>& bcs, AsySer& res);

    // perform running from infinity to 0, method: 0 default, 1 matching
    std::vector<Complex> amflow(std::vector<Rational>& patterns, Mat<BCSslim>& bcs, std::string direction = "NegIm", int method = 0);
    
    void print_dx(std::ostream& os = std::cerr);
    void print_ax(std::ostream& os = std::cerr);
    void print_bn(std::ostream& os = std::cerr);
    void print_bd(std::ostream& os = std::cerr);
    void print_exponent(std::ostream& os = std::cerr);

private:
    // Continue a block at the first integral without a reconstructed behavior.
    bool try_pow_log(int index, const std::string& x1_s, int fpl_wkpre,
                     std::vector<std::vector<Region>>& res);
    // resize the members to correct size
    void init();
    // translate the matrix from x0 to x1
    void matrix_translation(Complex x1);
    // transform the variable by eta->1/eta
    void matrix_inverse();
    // rescale the variable by a appropriate scale lambda, eta->lambda eta, to reduce the size of coefficients
    void matrix_rescale(bool on = true);
    // construct non-homogeneous terms for the i-th block, only used for regular points
    std::vector<Poly> map_rational_expansion(int index, std::vector<Poly>& exps);
    // regular expansion with explicit per-step truncation order (used by certified adaptive regular_run)
    void regular_expansion_order(Complex x1, std::vector<Complex>& bc, RegSer& res, int step_order);
    // generate the sparse homogeneous equations for a given block index with respect to the given behavior within totalorder
    std::vector<Eq> gen_homo_eqs(int index, const std::pair<Complex, int>& beh, int totalorder);
};

std::shared_ptr<MPSolver> setupDE(const std::vector<std::vector<std::string>>& diffeq_s,
    const std::unordered_map<std::string, Rational>& numeric, const std::string& var, int wkpre, int xorder);

} // namespace desolver

#endif // MPSOLVER_HPP
