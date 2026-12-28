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


// In-place accumulation: acc += f * poly (zero vector allocations, bit-exact real/imag fast paths)
inline void times_poly_add_inplace(Poly& acc, const Poly& f, const Poly& poly, size_t len = 0) {
    if (len == 0) len = f.size();
    else len = std::min(len, f.size());
    if (len == 0 || poly.empty()) return;
    auto& sc = thread_mpc_scratch(mpc_prec_bits(f[0]));
    const size_t psize = poly.size();
    for (size_t j = 0; j < psize; ++j) {
        if (mpc_is_exact_zero(poly[j])) continue;
        const auto* pj = poly[j].backend().data();
        for (size_t i = j; i < len; ++i) {
            if (mpc_is_exact_zero(f[i - j])) continue;
            mpc_mul_fast_noalias(sc.t1, f[i - j].backend().data(), pj);
            mpc_add_fast(acc[i].backend().data(), acc[i].backend().data(), sc.t1);
        }
    }
}

// In-place regular polynomial division: acc = acc / poly (zero vector allocations!)
inline void inverse_poly_inplace(Poly& acc, const Poly& poly) {
    if (poly.empty() || mpc_is_exact_zero(poly[0])) {
        throw std::invalid_argument("inverse_poly_inplace: denominator is zero or empty.");
    }
    const size_t flen = acc.size();
    if (flen == 0) return;
    const int wp = acc[0].precision();
    auto& sc = thread_mpc_scratch(mpc_prec_bits(acc[0]));

    Complex inv_p0(0, 0, wp);
    mpc_inv_into(inv_p0, poly[0]);
    const size_t psize = poly.size();

    if (psize == 1) {
        // Fast-path: constant denominator (often exact 1!)
        if (mpfr_zero_p(mpc_imagref(poly[0].backend().data())) &&
            mpfr_cmp_ui(mpc_realref(poly[0].backend().data()), 1UL) == 0) {
            return;
        }
        for (size_t i = 0; i < flen; ++i) {
            if (!mpc_is_exact_zero(acc[i])) mpc_mul_inplace(acc[i], inv_p0);
        }
        return;
    }

    // Collect nonzero tail indices j >= 1
    std::vector<size_t> nz_j;
    nz_j.reserve(psize);
    for (size_t j = 1; j < psize; ++j) {
        if (!mpc_is_exact_zero(poly[j])) nz_j.push_back(j);
    }

    for (size_t i = 0; i < flen; ++i) {
        for (size_t j : nz_j) {
            if (j > i) break;
            if (mpc_is_exact_zero(acc[i - j])) continue;
            mpc_mul_fast_noalias(sc.t1, acc[i - j].backend().data(), poly[j].backend().data());
            mpc_sub_fast(acc[i].backend().data(), acc[i].backend().data(), sc.t1);
        }
        if (!mpc_is_exact_zero(acc[i])) mpc_mul_inplace(acc[i], inv_p0);
    }
}

// multiply series f with poly (Phase-2 C2: zero-alloc raw MPC MAC for Complex, skip exact zeros)
template <typename T>
std::vector<T> times_poly(const std::vector<T>& f, const std::vector<T>& poly, size_t len = 0) {
    if (len == 0) len = f.size();
    else len = std::min(len, f.size());
    if (len == 0) return {};

    if constexpr (std::is_same_v<T, Complex>) {
        const int wp = f[0].precision();
        std::vector<Complex> res(len, Complex(0, 0, wp));
        times_poly_add_inplace(res, f, poly, len);
        return res;
    } else {
        std::vector<T> res(len, T(0));
        for (int i = 0; i < static_cast<int>(len); i++) {
            for (int j = 0; j < static_cast<int>(poly.size()); j++) {
                if (i - j < 0) break;
                res[i] += f[i - j] * poly[j];
            }
        }
        return res;
    }
}

// only for regular points. multiply series f with inverse of poly
template <typename T>
std::vector<T> inverse_poly(const std::vector<T>& f, const std::vector<T>& poly) {
    if (poly.empty() || poly[0] == T(0)) {
        throw std::invalid_argument("inverse_poly: denominator is zero or empty.");
    }
    const size_t flen = f.size();
    if (flen == 0) return {};

    if constexpr (std::is_same_v<T, Complex>) {
        std::vector<Complex> coe = f;
        inverse_poly_inplace(coe, poly);
        return coe;
    } else {
        std::vector<T> coe(flen, T(0));
        T inv_p0 = T(1) / poly[0];
        for (int i = 0; i < static_cast<int>(flen); i++) {
            coe[i] = f[i];
            for (int j = 1; j < static_cast<int>(poly.size()); j++) {
                if (i - j < 0) break;
                coe[i] -= coe[i - j] * poly[j];
            }
            coe[i] *= inv_p0;
        }
        return coe;
    }
}

// multiply series f with num / de, only for regular points
template <typename T>
std::vector<T> rational_expansion(const std::vector<T>& num, const std::vector<T>& de, const std::vector<T>& exps) {
    if constexpr (std::is_same_v<T, Complex>) {
        Poly res = times_poly(exps, num);
        inverse_poly_inplace(res, de);
        return res;
    } else {
        return inverse_poly(times_poly(exps, num), de);
    }
}

} // namespace desolver

#endif // SERIES_HPP
