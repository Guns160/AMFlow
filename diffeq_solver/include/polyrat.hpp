#ifndef POLYRAT_HPP
#define POLYRAT_HPP

#include <sstream>
#include <iomanip>
#include <mutex>
#include <complex>
#ifndef _WIN32
#include <unistd.h>
#endif
#if __has_include(<boost/process/v1.hpp>)
#include <boost/process/v1.hpp>
#elif __has_include(<boost/process.hpp>)
#include <boost/process.hpp>
#else
#error "Boost.Process headers not found"
#endif

#include "utils.hpp"

#ifndef MPSOLVE
#define MPSOLVE "mpsolve"
#endif

namespace desolver {

#if __has_include(<boost/process/v1.hpp>)
namespace bp = boost::process::v1;
#else
namespace bp = boost::process;
#endif

// multiply two polynomials, exact
template<typename T>
std::vector<T> poly_multiply(const std::vector<T>& poly1, const std::vector<T>& poly2) {
    std::vector<T> res;
    int n1 = poly1.size();
    int n2 = poly2.size();
    res.resize(n1 + n2 - 1);
    for (int i = 0; i < n1; i++) {
        for (int j = 0; j < n2; j++) {
            res[i + j] += poly1[i] * poly2[j];
        }
    }
    return res;
}

// sums up two polynomials, exact
template<typename T>
std::vector<T> poly_add(const std::vector<T>& poly1, const std::vector<T>& poly2) {
    int n1 = poly1.size();
    int n2 = poly2.size();
    std::vector<T> res;
    res.resize(std::max(n1, n2));
    for (int i = 0; i < n1; i++) res[i] += poly1[i];
    for (int i = 0; i < n2; i++) res[i] += poly2[i];
    
    return res;
}

// times a polynomial by a complex/rational number, exact
template<typename T>
void poly_times(std::vector<T>& poly, const T& num) {
    for (int i = 0; i < poly.size(); i++) poly[i] = poly[i] * num;
    return ;
}

// divide a polynomial by a complex number, exact
template<typename T>
void poly_divide(std::vector<T>& poly, const T& num) {
    for (size_t i = 0; i < poly.size(); i++) poly[i] = poly[i] / num;
    return ;
}

// find the first non-zero term of a polynomial, return the value
template<typename T>
T poly_first_nonzero(const std::vector<T>& poly) {
    if (poly.empty() || poly.back() == 0) {
        // should not happen as it means the polynomial is zero, but just in case
        throw std::runtime_error("poly_first_nonzero: polynomial is zero."); 
    }
    for (int i = 0; i < poly.size(); i++) {
        if (poly[i] != 0) return poly[i];
    }
    return 0;
}

// shift a polynomial by a complex/rational number, exact
template<typename T>
void poly_shift(std::vector<T>& poly, const T& num) {
    int n = poly.size() - 1;
    for (int i = 0; i < n; i++) {
        for (int j = n - 1; j >= i; j--) {
            poly[j] = poly[j] + poly[j + 1] * num;
        }
    }
    return ;
}


struct ComRat {
    Integer re;
    Integer im;
    Integer denom;

    void simplify() {
        if (denom < 0) {
            re = -re;
            im = -im;
            denom = -denom;
        }
        if (re == 0 && im == 0) {
            denom = 1;
            return;
        }
        Integer common = gcd(re, gcd(im, denom));
        re /= common;
        im /= common;
        denom /= common;
    }

    ComRat() : re(0), im(0), denom(1) {}
    ComRat(int r) : re(r), im(0), denom(1) {}
    ComRat(const std::string& s) : ComRat(Rational(s)) {}
    ComRat(const Integer& r) : re(r), im(0), denom(1) {}
    ComRat(const Integer& r, const Integer& d) : re(r), im(0), denom(d) { simplify(); }
    ComRat(const Integer& r, const Integer& i, const Integer& d) : re(r), im(i), denom(d) { simplify(); }

    ComRat(const Rational& r) : re(numerator(r)), im(0), denom(denominator(r)) {}
    ComRat(const Rational& r, const Rational& i) {
        Integer r_den = denominator(r);
        Integer i_den = denominator(i);

        denom = lcm(r_den, i_den);
        re = numerator(r) * (denom / r_den);
        im = numerator(i) * (denom / i_den);
        simplify();
    }

    Rational real() const { return Rational(re, denom); }
    Rational imag() const { return Rational(im, denom); }

    ComRat& operator+=(const ComRat& other) {
        Integer common_denom = lcm(denom, other.denom);
        Integer a_scale = common_denom / denom, b_scale = common_denom / other.denom;
        re = re * a_scale + other.re * b_scale;
        im = im * a_scale + other.im * b_scale;
        denom = common_denom;
        simplify();
        return *this;
    }

    ComRat& operator-=(const ComRat& other) {
        Integer common_denom = lcm(denom, other.denom);
        Integer a_scale = common_denom / denom, b_scale = common_denom / other.denom;
        re = re * a_scale - other.re * b_scale;
        im = im * a_scale - other.im * b_scale;
        denom = common_denom;
        simplify();
        return *this;
    }
};

inline Integer numerator(const ComRat& c) {
    return gcd(c.re, c.im);
}

inline Integer denominator(const ComRat& c) {
    return c.denom;
}

inline ComRat operator+(const ComRat& a, const ComRat& b) {
    ComRat result(a);
    result += b;
    return result;
}

inline ComRat operator-(const ComRat& a, const ComRat& b) {
    ComRat result(a);
    result -= b;
    return result;
}

inline ComRat operator*(const ComRat& a, const ComRat& b) {
    return ComRat(a.re * b.re - a.im * b.im,
                  a.re * b.im + a.im * b.re,
                  a.denom * b.denom);
}

inline ComRat operator/(const ComRat& a, const ComRat& b) {
    return ComRat(b.denom * (a.re * b.re + a.im * b.im),
                  b.denom * (a.im * b.re - a.re * b.im),
                  a.denom * (b.re * b.re + b.im * b.im));
}

inline ComRat operator-(const ComRat& a) {
    return ComRat(-a.re, -a.im, a.denom);
}

inline bool operator==(const ComRat& a, const ComRat& b) {
    // Assumes both a and b are simplified by constructor
    return a.re == b.re && a.im == b.im && a.denom == b.denom;
}

inline bool operator!=(const ComRat& a, const ComRat& b) {
    return !(a == b);
}

inline std::ostream& operator<<(std::ostream& os, const ComRat& c) {
    Rational re_rat(c.re, c.denom);
    Rational im_rat(c.im, c.denom);
    os << "(" << re_rat << "," << im_rat << ")";
    return os;
}

template<typename T>
inline Complex to_complex(const T& val, int precision) {
    if constexpr (std::is_same_v<T, Rational>) {
        return Complex(val, 0, precision);
    } else if constexpr (std::is_same_v<T, ComRat>) {
        return Complex(val.real(), val.imag(), precision);
    }
}

// convert a rational or complex rational polynomial to a complex polynomial
template<typename T>
inline void to_complex(const std::vector<T>& poly, std::vector<Complex>& res, int precision) {
    res.resize(poly.size());
    if constexpr (std::is_same_v<T, Rational>) {
        for (size_t i = 0; i < poly.size(); i++) {
            res[i].precision(precision);
            res[i] = poly[i];
        }
        return ;
    } else if constexpr (std::is_same_v<T, ComRat>) {
        for (size_t i = 0; i < poly.size(); i++) {
            res[i].precision(precision);
            res[i] = to_complex(poly[i], precision);
        }
        return ;
    } else {
        throw std::runtime_error("to_complex: Invalid type for conversion");
    }
}


// make a rational polynomial primitive
template <typename T>
T make_primitive(std::vector<T>& f) {
    if (f.empty()) return 1;
    Integer lcm_den = 1, gcd_num = 1;
    for (const auto& c : f) {
        lcm_den = lcm(lcm_den, denominator(c));
        gcd_num = gcd(gcd_num, numerator(c));
    }
    if (gcd_num == 0) return 1;
    T norm = T(lcm_den, gcd_num);
    poly_times(f, norm);
    return norm;
}

// trim trailing zeros from a polynomial
template<typename T>
void trim(std::vector<T>& coeffs) {
    while (!coeffs.empty() && coeffs.back() == T(0)) {
        coeffs.pop_back();
    }
}

// Divide with remainder (pseudo-division if needed)
template <typename T>
std::pair<std::vector<T>, std::vector<T>> divmod(const std::vector<T>& dividend, const std::vector<T>& divisor) {
    int n = dividend.size();
    int m = divisor.size();
    std::vector<T> q(std::max(0, n - m + 1), T(0)); // quotient
    std::vector<T> r = dividend; // remainder

    while (int(r.size()) >= m && !r.empty()) {
        T coef = r.back() / divisor.back();
        int deg_diff = int(r.size()) - m;
        q[deg_diff] = coef;

        for (size_t i = 0; i < divisor.size(); ++i) {
            r[deg_diff + i] = r[deg_diff + i] - coef * divisor[i];
        }
        trim(r);
    }
    return {q, r};
}

// dividend / divisor
template <typename T>
std::vector<T> quotient(const std::vector<T>& dividend, const std::vector<T>& divisor) {
    return divmod(dividend, divisor).first;
}

// dividend % divisor
template <typename T>
std::vector<T> mod(const std::vector<T>& dividend, const std::vector<T>& divisor) {
    return divmod(dividend, divisor).second;
}

// find the greatest common divisor of two polynomials
template <typename T>
std::vector<T> gcd(std::vector<T> a, std::vector<T> b) {
    while (!b.empty()) {
        std::vector<T> r = mod(a, b);
        make_primitive(r);
        a = std::move(b);
        b = std::move(r);
    }
    // make primitive
    make_primitive(a);
    return a;
}

// find the least common multiple of two polynomials
template <typename T>
std::vector<T> lcm(std::vector<T>& f, std::vector<T>& g) {
    int n = f.size();
    int m = g.size();
    // short circuit if f or g is zero
    if (n == 0) return g;
    if (m == 0) return f;
    std::vector<T> d;
    // short circuit if gcd is the same as either f or g
    if (n >= m) {
        d = gcd(f, g);
        if (d.size() == g.size()) return f;
    } else {
        d = gcd(g, f);
        if (d.size() == f.size()) return g;
    }
    // first divide then multiply
    std::vector<T> res = quotient(g, d);
    res = poly_multiply(res, f);
    make_primitive(res);
    // make primitive
    return res;
}

// not useful!
// find the least common multiple of a list of polynomials. modify in place, result is level[0]
template <typename T>
std::vector<T> lcm_list(std::vector<std::vector<T>>& level) {
    if (level.empty()) return {T(1)};
    while (level.size() > 1) {
        std::vector<std::vector<T>> next;
        next.reserve((level.size() + 1) / 2);

        for (size_t i = 0; i < level.size(); i += 2) {
            if (i + 1 == level.size()) {
                // odd element, carry forward
                next.push_back(level[i]);
            } else {
                next.push_back(lcm(level[i], level[i+1]));
            }
        }

        level.swap(next);
    }
    return level[0];
}

// dx * num / den = num_res / den_res
template <typename T>
void cancel(const std::vector<T>& dx, const std::vector<T>& num, const std::vector<T>& den, 
    std::vector<T>& num_res, std::vector<T>& den_res) {
    auto d = gcd(dx, den);
    den_res = quotient(den, d);
    auto norm = make_primitive(den_res);

    auto num_rat = quotient(dx, d);
    num_res = poly_multiply(num, num_rat);
    poly_times(num_res, norm);
    return ;
}


// other alternatives? hard to integrate mpsolve directly into the code.
inline std::string resolve_mpsolve_binary() {
    static const std::string resolved = []() -> std::string {
        std::string configured = MPSOLVE;
        if (!configured.empty() && configured.find('/') != std::string::npos) {
#ifndef _WIN32
            if (::access(configured.c_str(), X_OK) == 0) return configured;
#else
            return configured;
#endif
        }
#ifndef _WIN32
        const char* path_env = std::getenv("PATH");
        if (path_env) {
            std::string_view pv(path_env);
            size_t start = 0;
            while (start <= pv.size()) {
                size_t end = pv.find(':', start);
                std::string dir(pv.substr(start, end == std::string_view::npos ? pv.size() - start : end - start));
                if (!dir.empty()) {
                    std::string cand = dir + "/mpsolve";
                    if (::access(cand.c_str(), X_OK) == 0) return cand;
                }
                if (end == std::string_view::npos) break;
                start = end + 1;
            }
        }
#endif
        return configured.empty() ? std::string("mpsolve") : configured;
    }();
    return resolved;
}

inline std::vector<std::string> call_mpsolve(const std::vector<std::pair<std::string, std::string>>& coeffs, int workpre, bool is_complex) {
    std::stringstream input;
    input << "Monomial;\n";
    input << "Rational;\n";
    if (is_complex) input << "Complex;\n";
    else input << "Real;\n";
    input << "Degree=" << coeffs.size() - 1 << ";\n\n";
    for (const auto& c : coeffs) {
        if (is_complex) input << c.first << " " << c.second << "\n";
        else input << c.first << "\n";
    }

    int goal = workpre + 10;
    std::string mpsolve_path = resolve_mpsolve_binary();
    std::string arguments = " -G a -o " + std::to_string(goal);

    bp::ipstream pipe_out;
    bp::opstream pipe_in;
    bp::child c(mpsolve_path + arguments, bp::std_out > pipe_out, bp::std_in < pipe_in);
    pipe_in << input.str() << std::endl;
    pipe_in.close();

    std::vector<std::string> roots;
    std::string line;
    while (std::getline(pipe_out, line)) {
        if (!line.empty()) roots.push_back(line);
    }

    c.wait();
    return roots;
}

inline std::unordered_map<std::string, std::vector<std::string>>& mpsolve_root_cache() {
    static std::unordered_map<std::string, std::vector<std::string>> cache;
    return cache;
}

inline std::mutex& mpsolve_cache_mutex() {
    static std::mutex mtx;
    return mtx;
}

// calls mps_mpsolve to find roots of a polynomial with real or complex rational coefficients.
// Phase-2 optimization:
//  1. Strip trailing zeros & factor out exact root x = 0 (multiplicity z_mult).
//  2. Solve remaining degree 1 and degree 2 analytically in MPFR/MPC at (workpre + 20) digits
//     (zero external mpsolve subprocess spawns for ~90% of Feynman DE denominators & indicial eqs!).
//  3. Cache degree >= 3 mpsolve calls by exact canonical polynomial key + workpre.
template<typename T>
void call_mps_mpsolve(const std::vector<T>& poly_in, std::vector<std::pair<Complex, int>>& roots, int workpre) {
    roots.clear();
    // Trim leading high-degree zeros if any
    size_t hi = poly_in.size();
    while (hi > 0 && poly_in[hi - 1] == T(0)) --hi;
    if (hi < 2) return;

    // Extract exact x = 0 roots first (e.g. eta^k * q(eta))
    size_t lo = 0;
    while (lo < hi && poly_in[lo] == T(0)) ++lo;
    if (lo > 0) {
        roots.emplace_back(Complex(0, 0, workpre + 10), static_cast<int>(lo));
    }
    const size_t deg = hi - 1 - lo;
    if (deg == 0) return;

    const int calc_pre = workpre + 20;
    const Real chop = compare_chop(workpre);
    const mpfr_exp_t chop_exp = real_get_exp(chop);

    auto add_root = [&](const Complex& r_val, int mult) {
        for (auto& existing : roots) {
            if (fast_lt_chop(existing.first - r_val, chop, chop_exp)) {
                existing.second += mult;
                return;
            }
        }
        roots.emplace_back(r_val, mult);
    };

    // Exact degree 1: c0 + c1 * x = 0  =>  x = -c0 / c1
    if (deg == 1) {
        T root_exact = -(poly_in[lo] / poly_in[lo + 1]);
        add_root(to_complex(root_exact, calc_pre), 1);
        return;
    }

    // Exact degree 2: c0 + c1 * x + c2 * x^2 = 0
    if (deg == 2) {
        const T& c0 = poly_in[lo];
        const T& c1 = poly_in[lo + 1];
        const T& c2 = poly_in[lo + 2];
        // Exact rational discriminant: disc = c1^2 - 4*c0*c2
        T disc_exact = c1 * c1 - T(4) * c0 * c2;
        if (disc_exact == T(0)) {
            T double_root = -(c1 / (T(2) * c2));
            add_root(to_complex(double_root, calc_pre), 2);
            return;
        }
        T two_c2_exact = T(2) * c2;
        Complex c1_c = to_complex(c1, calc_pre);
        Complex two_c2 = to_complex(two_c2_exact, calc_pre);
        Complex disc_c = to_complex(disc_exact, calc_pre);
        Complex sq = sqrt(disc_c);
        Complex r1 = (-c1_c + sq) / two_c2;
        Complex r2 = (-c1_c - sq) / two_c2;
        add_root(r1, 1);
        add_root(r2, 1);
        return;
    }

    // Vieta-certified degree 3 solver (eliminates mpsolve subprocess forks for cubic denominators!)
    if (deg == 3) {
        std::vector<T> p(poly_in.begin() + lo, poly_in.begin() + hi);
        std::vector<T> dp = {p[1], T(T(2) * p[2]), T(T(3) * p[3])};
        trim(dp);
        auto g = gcd(p, dp);
        if (g.size() > 1 && g.size() < p.size()) {
            auto q = quotient(p, g);
            std::vector<std::pair<Complex, int>> rg, rq;
            call_mps_mpsolve(g, rg, workpre);
            call_mps_mpsolve(q, rq, workpre);
            for (const auto& kv : rg) add_root(kv.first, kv.second);
            for (const auto& kv : rq) add_root(kv.first, kv.second);
            return;
        }
        T r0_exact = p[0] / p[3];
        T r1_exact = p[1] / p[3];
        T r2_exact = p[2] / p[3];
        Complex a0 = to_complex(r0_exact, calc_pre);
        Complex a1 = to_complex(r1_exact, calc_pre);
        Complex a2 = to_complex(r2_exact, calc_pre);
        auto to_std_c = [](const Complex& z) -> std::complex<double> {
            return std::complex<double>(
                mpfr_get_d(mpc_realref(z.backend().data()), MPFR_RNDN),
                mpfr_get_d(mpc_imagref(z.backend().data()), MPFR_RNDN)
            );
        };
        std::complex<double> ca0 = to_std_c(a0), ca1 = to_std_c(a1), ca2 = to_std_c(a2);
        std::complex<double> pp = ca1 - ca2 * ca2 / 3.0;
        std::complex<double> qq = (2.0 * ca2 * ca2 * ca2 - 9.0 * ca2 * ca1 + 27.0 * ca0) / 27.0;
        std::complex<double> dd = std::sqrt(qq * qq / 4.0 + pp * pp * pp / 27.0);
        std::complex<double> u3 = -qq / 2.0 + dd;
        if (std::abs(u3) < std::abs(-qq / 2.0 - dd)) u3 = -qq / 2.0 - dd;
        std::complex<double> u = std::pow(u3, 1.0 / 3.0);
        std::complex<double> v = (std::abs(u) > 0.0) ? (-pp / (3.0 * u)) : std::complex<double>(0.0, 0.0);
        std::complex<double> w(-0.5, std::sqrt(3.0) * 0.5);
        std::complex<double> w2(-0.5, -std::sqrt(3.0) * 0.5);
        std::complex<double> init_r[3] = {
            u + v - ca2 / 3.0,
            u * w + v * w2 - ca2 / 3.0,
            u * w2 + v * w - ca2 / 3.0
        };
        Complex cr[3];
        const Real cert_tol = pow(Real(10), -(workpre + 8));
        const mpfr_exp_t cert_exp = real_get_exp(cert_tol);
        bool ok = true;
        for (int k = 0; k < 3; ++k) {
            cr[k] = Complex(init_r[k].real(), init_r[k].imag(), calc_pre);
            for (int it = 0; it < 10; ++it) {
                Complex f = ((cr[k] + a2) * cr[k] + a1) * cr[k] + a0;
                if (fast_lt_chop(f, cert_tol, cert_exp)) break;
                Complex df = (Complex(3, 0, calc_pre) * cr[k] + Complex(2, 0, calc_pre) * a2) * cr[k] + a1;
                if (mpc_is_exact_zero(df)) { ok = false; break; }
                cr[k] -= f / df;
            }
            Complex fres = ((cr[k] + a2) * cr[k] + a1) * cr[k] + a0;
            if (!fast_lt_chop(fres, cert_tol, cert_exp)) ok = false;
        }
        if (ok) {
            Complex v1 = (cr[0] + cr[1] + cr[2]) + a2;
            Complex v2 = (cr[0] * cr[1] + cr[1] * cr[2] + cr[2] * cr[0]) - a1;
            Complex v3 = (cr[0] * cr[1] * cr[2]) + a0;
            if (fast_lt_chop(v1, cert_tol, cert_exp) &&
                fast_lt_chop(v2, cert_tol, cert_exp) &&
                fast_lt_chop(v3, cert_tol, cert_exp)) {
                for (int k = 0; k < 3; ++k) add_root(cr[k], 1);
                return;
            }
        }
    }

    // Degree >= 3: normalize reduced polynomial, check cache, else call mpsolve
    std::vector<T> reduced(poly_in.begin() + lo, poly_in.begin() + hi);
    make_primitive(reduced);

    std::vector<std::pair<std::string, std::string>> coeff_strs;
    coeff_strs.reserve(reduced.size());
    bool is_complex = false;
    std::string cache_key;
    cache_key.reserve(reduced.size() * 24 + 16);
    cache_key += std::to_string(workpre);
    cache_key += '|';

    if constexpr (std::is_same_v<T, ComRat>) {
        is_complex = true;
        cache_key += 'C';
        for (const auto& c : reduced) {
            Rational re_rat(c.re, c.denom);
            Rational im_rat(c.im, c.denom);
            std::string rs = re_rat.str();
            std::string is = im_rat.str();
            cache_key += ';';
            cache_key += rs;
            cache_key += ',';
            cache_key += is;
            coeff_strs.emplace_back(std::move(rs), std::move(is));
        }
    } else {
        cache_key += 'R';
        for (const auto& c : reduced) {
            std::string rs = c.str();
            cache_key += ';';
            cache_key += rs;
            coeff_strs.emplace_back(std::move(rs), "0");
        }
    }

    std::vector<std::string> roots_str;
    bool hit = false;
    {
        std::lock_guard<std::mutex> lk(mpsolve_cache_mutex());
        auto it = mpsolve_root_cache().find(cache_key);
        if (it != mpsolve_root_cache().end()) {
            roots_str = it->second;
            hit = true;
        }
    }
    if (!hit) {
        roots_str = call_mpsolve(coeff_strs, workpre, is_complex);
        std::lock_guard<std::mutex> lk(mpsolve_cache_mutex());
        if (mpsolve_root_cache().size() < 4096) {
            mpsolve_root_cache().emplace(std::move(cache_key), roots_str);
        }
    }

    for (const auto& root_str : roots_str) {
        Complex c{root_str};
        add_root(c, 1);
    }
}


// Helper function to rationalize a *real* MPC number using continued fractions.
inline bool real_to_rational(const Real& value, Rational& result, int ratpre) {
    Real tol = pow(Real(10), -ratpre);
    // Trust 90% of the precision for the max denominator.
    const Integer MAX_DEN = pow(Integer(10), int(ratpre * 9 / 20));
    // 2x slowest convergence rate (golden ratio), only for when MAX_DEN fails.
    const int MAX_ITER = int(2.4 * ratpre);

    Real current = value;
    Integer num0 = 0, num1 = 1; // p[-1], p[-2]
    Integer den0 = 1, den1 = 0; // q[-1], q[-2]

    for (int iter = 0; iter < MAX_ITER; ++iter) {
        Integer ai = static_cast<Integer>(floor(current));

        // p_k = a_k * p_{k-1} + p_{k-2}
        // q_k = a_k * q_{k-1} + q_{k-2}
        Integer num = ai * num1 + num0;
        Integer den = ai * den1 + den0;

        if (den > MAX_DEN) {
            return false;
        }

        if (abs(Real(num) / Real(den) - value) < tol) {
            result = Rational(num, den);
            return true;
        }

        // Update p_{k-2} ← p_{k-1}, p_{k-1} ← p_k
        num0 = num1; num1 = num;
        den0 = den1; den1 = den;

        Real remainder = current - ai;
        if (abs(remainder) < tol) {
            result = Rational(num, den);
            return true;
        }

        current = 1 / remainder;
    }
    return false;
}

// Attempt to rationalize a MPC complex number.
// Returns true if successful and fills 'result' with a rational or complex rational.
template<typename T>
bool rationalize(const Complex& x, T& result, int ratpre) {
    if constexpr (std::is_same_v<T, Rational>) {
        Real tol = pow(Real(10), -ratpre);
        if (abs(imag(x)) > tol) {
            return false; // Not a real number
        }
        return real_to_rational(real(x), result, ratpre);
    }
    else if constexpr (std::is_same_v<T, ComRat>) {
        Rational re_rat, im_rat;
        bool re_ok = real_to_rational(real(x), re_rat, ratpre);
        bool im_ok = real_to_rational(imag(x), im_rat, ratpre);

        if (re_ok && im_ok) {
            result = ComRat(re_rat, im_rat);
            return true;
        }
        return false;
    }
    return false; // Should not be reached for supported types
}

} // namespace desolver

#endif // POLYRAT_HPP
