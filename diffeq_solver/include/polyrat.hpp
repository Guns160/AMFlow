#ifndef POLYRAT_HPP
#define POLYRAT_HPP

#include <sstream>
#include <iomanip>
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
inline std::vector<std::string> call_mpsolve(const std::vector<std::pair<std::string, std::string>>& coeffs, int workpre, bool is_complex) {
    std::stringstream input;
    input << "Monomial;" << std::endl;
    input << "Rational;" << std::endl;
    if (is_complex) input << "Complex;" << std::endl;
    else input << "Real;" << std::endl;
    input << "Degree=" << coeffs.size() - 1 << ";" << std::endl << std::endl;
    for (const auto& c : coeffs) {
        if (is_complex) input << c.first << " " << c.second << std::endl;
        else input << c.first << std::endl;
    }

    // put input to a file
    // std::ofstream file("input.txt");
    // file << input.str();

    int goal = workpre + 10;
    std::string mpsolve_path = MPSOLVE;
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

// calls mps_mpsolve to find roots of a polynomial with real or complex rational coefficients
template<typename T>
void call_mps_mpsolve(const std::vector<T>& poly, std::vector<std::pair<Complex, int>>& roots, int workpre) {
    roots.clear();
    if (poly.size() < 2) return;

    std::vector<std::pair<std::string, std::string>> coeff_strs;
    bool is_complex = false;

    if constexpr (std::is_same_v<T, ComRat>) {
        is_complex = true;
        for (const auto& c : poly) {
            Rational re_rat(c.re, c.denom);
            Rational im_rat(c.im, c.denom);
            coeff_strs.emplace_back(re_rat.str(), im_rat.str());
        }
    } else { // Assumes Rational
        for (const auto& c : poly) {
            coeff_strs.emplace_back(c.str(), "0");
        }
    }

    std::vector<std::string> roots_str = call_mpsolve(coeff_strs, workpre, is_complex);
    Real chop = compare_chop(workpre);
    for (const auto& root_str : roots_str) {
        Complex c{root_str};
        bool found = false;
        for (auto& root : roots) {
            if (abs(root.first - c) < chop) {
                root.second++;
                found = true;
                break;
            }
        }
        // the result is accurate enough by mpsolve, no need to chop imaginary part
        if (!found) roots.emplace_back(c, 1);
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
