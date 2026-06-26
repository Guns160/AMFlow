#ifndef REDCOEFF_HPP
#define REDCOEFF_HPP

#include <variant>

#include "diffeq.hpp"

namespace desolver {

// class derived from DiffEq for reduction coefficients
class RedCoeff : public DiffEq {
    size_t row;
    size_t col;
    Mat<Poly> num_coe;
    Mat<Poly> den_coe;
    // number of leading zeros in den_coe
    Mat<int> exponent;

public:
    // default constructor
    RedCoeff() {};
    // constructor for creating the differential equation from a matrix of strings, with rational number rules
    RedCoeff(const Mat<std::string>& matrix, const std::unordered_map<std::string, Rational> rules, 
        const std::string var, int workpre, int order) : DiffEq(matrix, rules, var, workpre, order, true) {
        init();
    }
    // constructor for creating the differential equation from a matrix of strings, with complex rational number rules
    RedCoeff(const Mat<std::string>& matrix, const std::unordered_map<std::string, ComRat> rules, 
        const std::string var, int workpre, int order): DiffEq(matrix, rules, var, workpre, order, true) {
        init();
    }

    // compute the reduction coefficients matrix dot a vector of series, only for regular points
    RegSer compute_series(RegSer& input);
    // compute the reduction coefficients matrix dot a vector of series, for singular points
    AsySer compute_series(AsySer& input);

private:
    // resize the members to correct size
    void init();
    // translate
    void matrix_translation(Complex x1);
    // invese. not used and tested now.
    void matrix_inverse();

};

} // namespace desolver

#endif // REDCOEFF_HPP