#ifndef SERIES_HPP
#define SERIES_HPP

#include "utils.hpp"

namespace desolver {

// struct for series at regular points, holding a complex number and a vector of series coefficients
struct RegSer {
    Complex point;
    std::vector<Poly> regser;

    // default constructor
    RegSer() {};
    RegSer(Complex point, const std::vector<Poly>& regser) : point(point), regser(regser) {};
    // a method to sums up the regser given a complex number x2
    void sum(const Complex& x2, std::vector<Complex>& res);
    // a method to integrate the regser from point to x2
    void integrate(const Complex& x2, std::vector<Complex>& res);
    // rescale regser in a block by x -> 1/lambda x
    void rescale(std::vector<int>& block, const std::vector<Complex>& lambda_powers);
};

// struct for series at singular points, holding a complex number, behaviors and series coefficients
struct AsySer {
    Complex point;
    std::vector<std::vector<Region>> behaviors;
    std::vector<std::vector<Mat<Complex>>> asyser;

    // default constructor
    AsySer() {};
    AsySer(Complex point, const std::vector<std::vector<Region>>& behaviors, const std::vector<std::vector<Mat<Complex>>>& asyser) : 
        point(point), behaviors(behaviors), asyser(asyser) {};
    // a method to sums up the asyser given a complex number x2
    void sum(const Complex& x2, std::vector<Complex>& res, int prescription = 1);
    // a method to integrate the asyser from point to x2
    int integrate(const Complex& x2, std::vector<Complex>& res, int prescription = 1);
    // rescale asyser in a block by x -> 1/lambda x
    void rescale(std::vector<int>& block, const std::vector<Complex>& lambda_powers);
};

// rescale nh by x -> lambda x
void rescale_nh(std::vector<Complex>& nh, Region block_beh, int blen, const std::vector<Complex>& lambda_powers);

// sum the series of bb.
std::vector<Complex> bbsum(Complex& x1, Complex& x2, Complex& mu, int blen, int logk, int totalorder, 
    std::vector<Complex>& bb, int prescription = 1);
// sum the series of kk
std::vector<std::vector<Complex>> kksum(Complex& x1, Complex& x2, Complex& mu, int blen, int logk, int totalorder, 
    std::vector<std::vector<Complex>>& kk, int prescription = 1);

// complex logarithm with different prescriptions
Complex mylog(const Complex& x, int prescription = 1);
Complex mypow(const Complex& x, const Complex& y, int prescription = 1);

// print functions
void print_behavior(std::vector<std::vector<Region>>& behs, std::ostream& os = std::cerr, bool mathematica = true);
void print_regser(RegSer& res, std::ostream& os = std::cerr, bool mathematica = true);
void print_asyser(AsySer& res, std::ostream& os = std::cerr, bool mathematica = true);

// only for singular points. from -1 to f.size(), less than -1 order are discarded
// multiply series f with inverse of poly, with exponent exp (leading zeros in poly) and offset off (subbeh - beh), for singular points
Poly inverse_poly(const Poly& f, const Poly& poly, int exp, int off);
// pick out the result at zero
std::vector<Complex> pick_zero(AsySer& res);


// multiply series f with poly
template <typename T>
std::vector<T> times_poly(const std::vector<T>& f, const std::vector<T>& poly, size_t len = 0) {
    // if unspecified len (len == 0), use f.size() as default
    if (len == 0) len = f.size();
    else len = std::min(len, f.size());
    std::vector<T> res(len, T(0));
    for (int i = 0; i < len; i++) {
        for (int j = 0; j < (int)poly.size(); j++) {
            if (i - j < 0) break;
            res[i] += f[i - j] * poly[j];
        }
    }
    return res;
}

// only for regular points. multiply series f with inverse of poly
template <typename T>
std::vector<T> inverse_poly(const std::vector<T>& f, const std::vector<T>& poly) {
    if (poly.empty() || poly[0] == T(0)) {
        throw std::invalid_argument("inverse_poly: denominator is zero or empty.");
    }
    std::vector<T> coe(f.size(), T(0));
    for (int i = 0; i < (int)f.size(); i++) {
        coe[i] = f[i];
        for (int j = 1; j < (int)poly.size(); j++) {
            if (i - j < 0) break;
            coe[i] -= coe[i - j] * poly[j];
        }
        coe[i] /= poly[0];
    }
    return coe;
}

// multiply series f with num / de, only for regular points
template <typename T>
std::vector<T> rational_expansion(const std::vector<T>& num, const std::vector<T>& de, const std::vector<T>& exps) {
    return inverse_poly(times_poly(exps, num), de);
}

} // namespace desolver

#endif // SERIES_HPP
