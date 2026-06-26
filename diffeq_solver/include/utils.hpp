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

// determine if x is zero within a tolerance
template<typename T>
inline bool is_zero(const T& x, const Real& chop) {
    return abs(x) < chop;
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
    for (size_t i = 0; i < len; i++) if (!is_zero(v[i], chop)) return i;
    return -1;
}

} // namespace desolver

#endif // UTILS_HPP
