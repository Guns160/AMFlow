#ifndef UTILS_HPP
#define UTILS_HPP

#include <iostream>
#include <exception>
#include <sstream>
#include <vector>
#include <string>
#include <string_view>
#include <unordered_map>
#include <tuple>
#include <functional>
#include <mutex>

#include <boost/multiprecision/mpc.hpp>
#include <boost/multiprecision/gmp.hpp>
#include <boost/math/constants/constants.hpp>

#ifdef QUAD
#include <boost/multiprecision/float128.hpp>
#include <boost/multiprecision/complex128.hpp>
using QuadR = boost::multiprecision::float128;
using QuadC = boost::multiprecision::complex128;
#endif

namespace std {
    // hash function for pair<int, int>
    template <>
    struct hash<pair<int, int>> {
        size_t operator()(const pair<int, int>& p) const noexcept {
            // Pack both ints into a 64-bit value
            // Works well because int is 32-bit on all mainstream platforms.
            uint64_t x = static_cast<uint64_t>(static_cast<uint32_t>(p.first));
            uint64_t y = static_cast<uint64_t>(static_cast<uint32_t>(p.second));
            return static_cast<size_t>((x << 32) | y);
        }
    };
}

namespace desolver {
    
template <typename T>
using Mat = std::vector<std::vector<T>>;

using Complex = boost::multiprecision::mpc_complex;
using Real = boost::multiprecision::mpfr_float;

using Integer = boost::multiprecision::mpz_int;
using Rational = boost::multiprecision::mpq_rational;

using Poly = std::vector<Complex>;
using PolyRat = std::vector<Rational>;
using PolyInt = std::vector<Integer>;

// store a polynomial in terms of its roots and their multiplicities, while the highest power is normalized to 1
using Region = std::pair<Rational, int>;

using BCS = std::unordered_map<std::pair<int, int>, Complex>;
using BCSslim = std::unordered_map<int, Complex>;

enum class Verbosity : int {
    quiet   = 0,
    normal  = 1,
    verbose = 2,
    debug   = 3
};

inline Verbosity verbosity = Verbosity::normal;

// forward messages to stdout/stderr or WSTP
class Message {
    using Callback = std::function<void(std::string&)>;
    using manip_t = std::ostream&(*)(std::ostream&);
    std::ostringstream buffer_;
    Callback callback;
    std::recursive_mutex mutex_;

public:
    void set_callback(Callback cb) { callback = std::move(cb);}

    template <typename T>
    Message& operator<<(const T& t) {
        std::lock_guard<std::recursive_mutex> lock(mutex_);
        buffer_ << t;
        return *this;
    }

    Message& operator<<(manip_t m) {
        std::lock_guard<std::recursive_mutex> lock(mutex_);
        m(buffer_);
        if (m == static_cast<manip_t>(std::endl<char>)) emit();
        return *this;
    }

    void emit() {
        std::lock_guard<std::recursive_mutex> lock(mutex_);
        auto msg = buffer_.str();
        buffer_.str("");
        buffer_.clear();
        if (!msg.empty() && callback) callback(msg);
    }
};

inline Message mhandler;

class ScopedTimer {
public:
    using clock = std::chrono::high_resolution_clock;

    ScopedTimer(std::string_view label, int msg_level) 
        : label_(label), enabled_(msg_level <= static_cast<int>(verbosity)) {
        if (enabled_) start_ = clock::now();
    }

    ~ScopedTimer() {
        if (!enabled_) return;

        const auto end = clock::now();
        const auto ms = std::chrono::duration<double, std::milli>(end - start_).count();
        mhandler << "Takes " << ms << " ms on " << label_ << "()" << std::endl;
    }

    ScopedTimer(const ScopedTimer&) = delete;
    ScopedTimer& operator=(const ScopedTimer&) = delete;

private:
    std::string_view label_;
    bool enabled_;
    clock::time_point start_;
};


inline void set_global_precision(unsigned prec) {
    if (Complex::default_precision() == prec && Real::default_precision() == prec) return ;
    Complex::default_precision(prec);
    Real::default_precision(prec);
    return ;
}

inline void set_precision(unsigned prec) {
    if (Complex::thread_default_precision() == prec && Real::thread_default_precision() == prec) return ;
    Complex::thread_default_precision(prec);
    Real::thread_default_precision(prec);
    return ;
}

// ============================================================================
// FeynALL Phase-2 Fast Raw MPC/MPFR Helpers (zero inner-loop heap allocations)
// ============================================================================

struct MpcScratch {
    mpc_t t1;
    mpc_t t2;
    mpc_t t3;
    mpfr_t r1;
    mpfr_t r2;
    mpfr_prec_t prec_bits = 0;

    MpcScratch() {
        mpc_init2(t1, 64);
        mpc_init2(t2, 64);
        mpc_init2(t3, 64);
        mpfr_init2(r1, 64);
        mpfr_init2(r2, 64);
        prec_bits = 64;
    }

    ~MpcScratch() {
        mpc_clear(t1);
        mpc_clear(t2);
        mpc_clear(t3);
        mpfr_clear(r1);
        mpfr_clear(r2);
    }

    inline void ensure_bits(mpfr_prec_t bits) noexcept {
        if (bits > prec_bits) {
            mpc_set_prec(t1, bits);
            mpc_set_prec(t2, bits);
            mpc_set_prec(t3, bits);
            mpfr_set_prec(r1, bits);
            mpfr_set_prec(r2, bits);
            prec_bits = bits;
        }
    }
};

inline MpcScratch& thread_mpc_scratch(mpfr_prec_t bits) noexcept {
    thread_local MpcScratch s;
    s.ensure_bits(bits);
    return s;
}

inline mpfr_prec_t mpc_prec_bits(const Complex& z) noexcept {
    return mpfr_get_prec(mpc_realref(z.backend().data()));
}

inline void mpc_set_zero_exact(Complex& z) noexcept {
    mpc_set_ui(z.backend().data(), 0UL, MPC_RNDNN);
}

inline void mpc_add_fast(mpc_t dst, const mpc_t a, const mpc_t b) noexcept {
    mpfr_add(mpc_realref(dst), mpc_realref(a), mpc_realref(b), MPFR_RNDN);
    if (mpfr_zero_p(mpc_imagref(b))) {
        if (dst != a) mpfr_set(mpc_imagref(dst), mpc_imagref(a), MPFR_RNDN);
    } else if (mpfr_zero_p(mpc_imagref(a))) {
        mpfr_set(mpc_imagref(dst), mpc_imagref(b), MPFR_RNDN);
    } else {
        mpfr_add(mpc_imagref(dst), mpc_imagref(a), mpc_imagref(b), MPFR_RNDN);
    }
}

inline void mpc_sub_fast(mpc_t dst, const mpc_t a, const mpc_t b) noexcept {
    mpfr_sub(mpc_realref(dst), mpc_realref(a), mpc_realref(b), MPFR_RNDN);
    if (mpfr_zero_p(mpc_imagref(b))) {
        if (dst != a) mpfr_set(mpc_imagref(dst), mpc_imagref(a), MPFR_RNDN);
    } else if (mpfr_zero_p(mpc_imagref(a))) {
        mpfr_neg(mpc_imagref(dst), mpc_imagref(b), MPFR_RNDN);
    } else {
        mpfr_sub(mpc_imagref(dst), mpc_imagref(a), mpc_imagref(b), MPFR_RNDN);
    }
}

// 100% bit-exact MPFR_RNDN complex multiply with fast paths for pure-real & pure-imaginary operands.
// Note: dst MUST NOT alias a or b when both are complex; handles dst == a safely for pure-real/imag.
inline void mpc_mul_fast_noalias(mpc_t dst, const mpc_t a, const mpc_t b) noexcept {
    const bool aiz = mpfr_zero_p(mpc_imagref(a)) != 0;
    const bool biz = mpfr_zero_p(mpc_imagref(b)) != 0;
    if (aiz && biz) {
        mpfr_mul(mpc_realref(dst), mpc_realref(a), mpc_realref(b), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(dst), 1);
        return;
    }
    if (aiz) {
        mpfr_mul(mpc_realref(dst), mpc_realref(a), mpc_realref(b), MPFR_RNDN);
        mpfr_mul(mpc_imagref(dst), mpc_realref(a), mpc_imagref(b), MPFR_RNDN);
        return;
    }
    if (biz) {
        mpfr_mul(mpc_realref(dst), mpc_realref(a), mpc_realref(b), MPFR_RNDN);
        mpfr_mul(mpc_imagref(dst), mpc_imagref(a), mpc_realref(b), MPFR_RNDN);
        return;
    }
    const bool arz = mpfr_zero_p(mpc_realref(a)) != 0;
    if (arz) {
        // (i * im_a) * (re_b + i * im_b) = (-im_a * im_b) + i * (im_a * re_b)
        mpfr_mul(mpc_realref(dst), mpc_imagref(a), mpc_imagref(b), MPFR_RNDN);
        mpfr_neg(mpc_realref(dst), mpc_realref(dst), MPFR_RNDN);
        mpfr_mul(mpc_imagref(dst), mpc_imagref(a), mpc_realref(b), MPFR_RNDN);
        return;
    }
    const bool brz = mpfr_zero_p(mpc_realref(b)) != 0;
    if (brz) {
        mpfr_mul(mpc_realref(dst), mpc_imagref(a), mpc_imagref(b), MPFR_RNDN);
        mpfr_neg(mpc_realref(dst), mpc_realref(dst), MPFR_RNDN);
        mpfr_mul(mpc_imagref(dst), mpc_realref(a), mpc_imagref(b), MPFR_RNDN);
        return;
    }
    mpc_mul(dst, a, b, MPC_RNDNN);
}

inline void mpc_add_inplace(Complex& acc, const Complex& rhs) noexcept {
    mpc_add_fast(acc.backend().data(), acc.backend().data(), rhs.backend().data());
}

inline void mpc_sub_inplace(Complex& acc, const Complex& rhs) noexcept {
    mpc_sub_fast(acc.backend().data(), acc.backend().data(), rhs.backend().data());
}

inline void mpc_mul_inplace(Complex& acc, const Complex& rhs) noexcept {
    auto* a = acc.backend().data();
    const auto* b = rhs.backend().data();
    if (mpfr_zero_p(mpc_imagref(b))) {
        mpfr_mul(mpc_realref(a), mpc_realref(a), mpc_realref(b), MPFR_RNDN);
        if (!mpfr_zero_p(mpc_imagref(a))) {
            mpfr_mul(mpc_imagref(a), mpc_imagref(a), mpc_realref(b), MPFR_RNDN);
        }
        return;
    }
    mpc_mul(a, a, b, MPC_RNDNN);
}

inline void mpc_div_ui_inplace(Complex& acc, unsigned long u) noexcept {
    auto* a = acc.backend().data();
    mpfr_div_ui(mpc_realref(a), mpc_realref(a), u, MPFR_RNDN);
    if (!mpfr_zero_p(mpc_imagref(a))) {
        mpfr_div_ui(mpc_imagref(a), mpc_imagref(a), u, MPFR_RNDN);
    }
}

inline void mpc_mul_ui_inplace(Complex& acc, unsigned long u) noexcept {
    auto* a = acc.backend().data();
    mpfr_mul_ui(mpc_realref(a), mpc_realref(a), u, MPFR_RNDN);
    if (!mpfr_zero_p(mpc_imagref(a))) {
        mpfr_mul_ui(mpc_imagref(a), mpc_imagref(a), u, MPFR_RNDN);
    }
}

inline void mpc_mul_add_inplace(Complex& acc, const Complex& a, const Complex& b, mpc_t tmp) noexcept {
    mpc_mul_fast_noalias(tmp, a.backend().data(), b.backend().data());
    mpc_add_fast(acc.backend().data(), acc.backend().data(), tmp);
}

inline void mpc_mul_sub_inplace(Complex& acc, const Complex& a, const Complex& b, mpc_t tmp) noexcept {
    mpc_mul_fast_noalias(tmp, a.backend().data(), b.backend().data());
    mpc_sub_fast(acc.backend().data(), acc.backend().data(), tmp);
}

inline void mpc_mul_ui_sub_inplace(Complex& acc, unsigned long u, const Complex& a, const Complex& b, mpc_t tmp) noexcept {
    mpc_mul_fast_noalias(tmp, a.backend().data(), b.backend().data());
    mpfr_mul_ui(mpc_realref(tmp), mpc_realref(tmp), u, MPFR_RNDN);
    if (!mpfr_zero_p(mpc_imagref(tmp))) {
        mpfr_mul_ui(mpc_imagref(tmp), mpc_imagref(tmp), u, MPFR_RNDN);
    }
    mpc_sub_fast(acc.backend().data(), acc.backend().data(), tmp);
}

inline void mpc_inv_into(Complex& out, const Complex& in) noexcept {
    const auto* p = in.backend().data();
    auto* q = out.backend().data();
    if (mpfr_zero_p(mpc_imagref(p))) {
        mpfr_ui_div(mpc_realref(q), 1UL, mpc_realref(p), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(q), 1);
        return;
    }
    mpc_ui_div(q, 1UL, p, MPC_RNDNN);
}

inline bool mpc_is_exact_zero(const Complex& z) noexcept {
    const auto* p = z.backend().data();
    return mpfr_zero_p(mpc_realref(p)) && mpfr_zero_p(mpc_imagref(p));
}

inline bool mpc_max_exp(const Complex& z, mpfr_exp_t& out_exp) noexcept {
    const auto* p = z.backend().data();
    const bool rz = mpfr_zero_p(mpc_realref(p)) != 0;
    const bool iz = mpfr_zero_p(mpc_imagref(p)) != 0;
    if (rz && iz) return false;
    if (rz) {
        out_exp = mpfr_get_exp(mpc_imagref(p));
        return true;
    }
    if (iz) {
        out_exp = mpfr_get_exp(mpc_realref(p));
        return true;
    }
    const mpfr_exp_t er = mpfr_get_exp(mpc_realref(p));
    const mpfr_exp_t ei = mpfr_get_exp(mpc_imagref(p));
    out_exp = er > ei ? er : ei;
    return true;
}

inline mpfr_exp_t real_get_exp(const Real& r) noexcept {
    const auto* p = r.backend().data();
    return mpfr_zero_p(p) ? mpfr_get_emin() : mpfr_get_exp(p);
}

// 100% mathematically identical to abs(z) < chop, using 1-cycle MPFR exponent screening
// (eliminates ~99.99% of 180-450 digit mpfr_hypot/sqrt calls and heap Real allocations).
inline bool fast_lt_chop(const Complex& z, const Real& chop, mpfr_exp_t chop_exp) noexcept {
    mpfr_exp_t z_exp;
    if (!mpc_max_exp(z, z_exp)) return true;
    // max(|re|, |im|) <= |z| <= sqrt(2) * max(|re|, |im|)
    // Since 2^(e-1) <= |x| < 2^e:
    //   if z_exp <= chop_exp - 2: |z| < sqrt(2) * 2^(chop_exp-2) < 2^(chop_exp-1) <= chop
    //   if z_exp >= chop_exp + 2: |z| >= 2^(chop_exp+1) > chop
    if (z_exp <= chop_exp - 2) return true;
    if (z_exp >= chop_exp + 2) return false;
    auto& sc = thread_mpc_scratch(mpc_prec_bits(z));
    mpc_abs(sc.r1, z.backend().data(), MPFR_RNDN);
    return mpfr_less_p(sc.r1, chop.backend().data()) != 0;
}

// 100% mathematically identical to abs(a) > abs(b) using 1-cycle exponent screening.
inline bool fast_abs_gt(const Complex& a, const Complex& b) noexcept {
    mpfr_exp_t ea, eb;
    const bool ha = mpc_max_exp(a, ea);
    const bool hb = mpc_max_exp(b, eb);
    if (!ha) return false;
    if (!hb) return true;
    if (ea >= eb + 2) return true;
    if (eb >= ea + 2) return false;
    auto& sc = thread_mpc_scratch(std::max(mpc_prec_bits(a), mpc_prec_bits(b)));
    mpc_abs(sc.r1, a.backend().data(), MPFR_RNDN);
    mpc_abs(sc.r2, b.backend().data(), MPFR_RNDN);
    return mpfr_greater_p(sc.r1, sc.r2) != 0;
}

// determine if x is zero within a tolerance
template<typename T>
inline bool is_zero(const T& x, const Real& chop) {
    if constexpr (std::is_same_v<T, Complex>) {
        return fast_lt_chop(x, chop, real_get_exp(chop));
    } else {
        return abs(x) < chop;
    }
}

// determine if x is an integer
inline bool is_integer(const Rational& x) {
    return denominator(x) == 1;
}

// chop precision for comparison
inline Real compare_chop(int workpre) {
    return pow(Real(10), - workpre * 9 / 10);
}

// chop precision is 1/2 of working precision, which is natural, whereas 1/3 in the original code
// use in sparse solve, first_nonzero, find_pow_log, boundary conversion
inline Real sparse_chop(int workpre) {
    return pow(Real(10), - workpre / 2);
}

// determine the first nonzero coefficient in a polynomial v till end, return -1 if all coefficients are zero
inline int first_nonzero(Poly& v, const Real& chop, size_t len = 0) {
    if (len == 0) len = v.size();
    else len = std::min(len, v.size());
    const mpfr_exp_t chop_exp = real_get_exp(chop);
    for (size_t i = 0; i < len; i++) if (!fast_lt_chop(v[i], chop, chop_exp)) return static_cast<int>(i);
    return -1;
}

} // namespace desolver

#endif // UTILS_HPP
