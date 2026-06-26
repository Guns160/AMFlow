#ifndef DIFFEQ_HPP
#define DIFFEQ_HPP

#include <variant>
#include <stack>
#include <map>

#include "series.hpp"
#include "polyrat.hpp"
#include "frobenius.hpp"
#include "sparse.hpp"
#include "utils.hpp"

namespace desolver {

// direction enum class
enum class Direction { 
    Re, 
    Im, 
    NegRe, 
    NegIm 
};

// method enum class
enum class Method { 
    All, 
    Input, 
    Zero 
};

// interval tuple(exp, start, end, workpre)
using Interval = std::tuple<Complex, Complex, Complex, int>;

bool complex_diffeq(const std::vector<std::vector<std::string>>& diffeq_s);

// Base class for differential equation
class DiffEq {
protected:
    int workpre;
    int order; // order of the series

    // dx, ax, bn, bd at 0 in rational form
    struct realElem {
        Mat<std::vector<Rational>> num;
        Mat<std::vector<Rational>> den;
        std::vector<std::vector<Rational>> dx0;
        // blocks.size(), blocks[i].size(), blocks[i].size()
        std::vector<Mat<std::vector<Rational>>> ax0;
        // bn/bd/exponent structure: blocks.size(), blocks[i].size(), subids[i].size()
        std::vector<Mat<std::vector<Rational>>> bn0;
        std::vector<Mat<std::vector<Rational>>> bd0;
        // lcm of all denominators
        std::vector<std::vector<Rational>> den_polys; 
    };
    struct complexElem {
        Mat<std::vector<ComRat>> num;
        Mat<std::vector<ComRat>> den;
        std::vector<std::vector<ComRat>> dx0;
        std::vector<Mat<std::vector<ComRat>>> ax0;
        std::vector<Mat<std::vector<ComRat>>> bn0;
        std::vector<Mat<std::vector<ComRat>>> bd0;
        std::vector<std::vector<ComRat>> den_polys;
    };

    using Storage = std::variant<realElem, complexElem>;
    Storage storage; // storage for the differential equation at 0

    Mat<bool> bool_matrix; // structure: matrix.size(), matrix.size()
    std::vector<std::vector<int>> blocks; // structure: number of blocks, integral indices in the block
    std::vector<std::vector<int>> sub_blocks; // structure: number of blocks, block indices of the subblocks
    std::vector<std::vector<int>> subids; // structure: number of blocks, integral indices in the subblocks
    std::vector<Complex> poles; // poles of the differential equation
    std::vector<int> rank; // rank of poles

public:
    inline static int ratpre = 100; // working precision for poles (DESovler.m ratpre equivalent)
    inline static int exorder = 20; // extra order for singular expansion
    inline static int runleng = 1000; // maximum length of the run
    
    inline static int prescription = 1; // default prescription for logarithm and power functions

    inline static bool filter = true; // whether to filter the behaviors at singular points, default true
    inline static int shiftorder = 10; // remove at most leading zeros in the behaviors, default 10 

    // default constructor
    DiffEq() {};
    // constructor for creating the differential equation from a matrix of strings, with rational number rules
    DiffEq(const Mat<std::string>& matrix, const std::unordered_map<std::string, Rational>& rules,
        const std::string& var, int workpre, int order, bool skip_prepare = false);
    // constructor for creating the differential equation from a matrix of strings, with complex rational number rules
    DiffEq(const Mat<std::string>& matrix, const std::unordered_map<std::string, ComRat>& rules,
        const std::string& var, int workpre, int order, bool skip_prepare = false);

    // virtual destructor
    virtual ~DiffEq() = default;

    // reset the parameters
    void reset(int workpre, int order);

    // get the poles of the DE
    void get_poles();

    // running points from ini to fin
    std::vector<Complex> run_segment(Complex ini, Complex fin);
    // running points from ini to fin by matching
    std::vector<Interval> run_interval(Complex ini, Complex fin, Method method = Method::All, const std::vector<Complex>& poles_phy = {});
    
    // running points from infinity to 0 along a given direction
    std::vector<Complex> run_eta_dir(Complex dir);
    // running points from infinity to 0 with default direction -Im
    std::vector<Complex> run_eta(std::string direction_str = "-Im");

    void print_num(std::ostream& os = std::cerr);
    void print_den(std::ostream& os = std::cerr);  
    void print_bool_matrix(std::ostream& os = std::cerr);
    void print_blocks(std::ostream& os = std::cerr);
    void print_sub_blocks(std::ostream& os = std::cerr);
    void print_subids(std::ostream& os = std::cerr);
    void print_poles(std::ostream& os = std::cerr);

protected:
    // preparate the matrix for solution
    void prepare_matrix();

private:
    // analyze the blocks of the matrix
    void analyze_block();
    // find the subsector integrals of a given block
    std::vector<int> block_subint(std::vector<int>& block);
    // sort the blocks of the matrix and find the subblocks
    void sort_blocks();
    // find the nonhomogeneous equations of the matrix using rational gcd
    void nonhomo_equations_rational();
};

} // namespace desolver

#endif // DIFFEQ_HPP
