#include "polylt.hpp"

namespace desolver {

// Constructor implementation
PolyLt::PolyLt(int lt0, const std::vector<Complex>& coeff) {
    int pos = 0;
    int size = static_cast<int>(coeff.size());
    const mpfr_exp_t chop_exp = real_get_exp(chop);

    for (int i = 0; i < size; i++) {
        if (!fast_lt_chop(coeff[i], chop, chop_exp)) {
            pos = i;
            break;
        }
        if (i == size - 1) {
            lt = 0;
            coeffs.assign(1, Complex(0, 0, workpre));
            return;
        }
    }

    coeffs.resize(size - pos);
    for (int i = 0; i < size - pos; i++) coeffs[i] = coeff[pos + i];
    lt = lt0 + pos;
}

PolyLt::PolyLt(Complex c, int len) {
    lt = 0;
    coeffs.resize(len, Complex(0, 0, workpre));
    coeffs[0] = std::move(c);
}

// Arithmetic operations (Phase-2 C5: zero-alloc raw MPC MAC + precomputed inverse + fast_lt_chop)
PolyLt PolyLt::operator*(const PolyLt& rhs) {
    const int len = static_cast<int>(coeffs.size());
    const mpfr_exp_t chop_exp = real_get_exp(chop);
    if (fast_lt_chop(coeffs[0], chop, chop_exp) || fast_lt_chop(rhs.coeffs[0], chop, chop_exp))
        return PolyLt(Complex(0, 0, workpre), len);

    auto& sc = thread_mpc_scratch(mpc_prec_bits(coeffs[0]));
    std::vector<Complex> res(len, Complex(0, 0, workpre));
    const int rlen = static_cast<int>(rhs.coeffs.size());
    int pos = 0;
    Complex temp(0, 0, workpre);

    for (int i = 0; i < len; i++) {
        mpc_set_zero_exact(temp);
        const int jmax = std::min(rlen, i + 1);
        for (int j = 0; j < jmax; j++) {
            const Complex& a = coeffs[i - j];
            const Complex& b = rhs.coeffs[j];
            if (mpc_is_exact_zero(a) || mpc_is_exact_zero(b)) continue;
            mpc_mul_add_inplace(temp, a, b, sc.t1);
        }
        if (i == pos && fast_lt_chop(temp, chop, chop_exp)) {
            pos++;
        } else {
            res[i - pos] = temp;
        }
    }

    return PolyLt(lt + rhs.lt + pos, std::move(res));
}

PolyLt PolyLt::operator/(const PolyLt& rhs) {
    const int len = static_cast<int>(coeffs.size());
    const mpfr_exp_t chop_exp = real_get_exp(chop);
    if (fast_lt_chop(coeffs[0], chop, chop_exp)) return PolyLt(Complex(0, 0, workpre), len);

    auto& sc = thread_mpc_scratch(mpc_prec_bits(coeffs[0]));
    std::vector<Complex> res(len, Complex(0, 0, workpre));
    Complex inv_r0(0, 0, workpre);
    mpc_inv_into(inv_r0, rhs.coeffs[0]);

    const int rlen = static_cast<int>(rhs.coeffs.size());
    int pos = 0;
    Complex temp(0, 0, workpre);

    for (int i = 0; i < len; i++) {
        temp = coeffs[i];
        const int jmax = std::min(rlen, i + 1);
        for (int j = 1; j < jmax; j++) {
            const Complex& b = rhs.coeffs[j];
            const Complex& r = res[i - j];
            if (mpc_is_exact_zero(b) || mpc_is_exact_zero(r)) continue;
            mpc_mul_sub_inplace(temp, b, r, sc.t1);
        }
        mpc_mul_inplace(temp, inv_r0);
        if (i == pos && fast_lt_chop(temp, chop, chop_exp)) {
            pos++;
        } else {
            res[i - pos] = temp;
        }
    }

    return PolyLt(lt - rhs.lt + pos, std::move(res));
}

PolyLt PolyLt::operator+(const PolyLt& rhs) {
    const int len = static_cast<int>(coeffs.size());
    const mpfr_exp_t chop_exp = real_get_exp(chop);
    std::vector<Complex> res(len, Complex(0, 0, workpre));
    const int nlt = std::min(lt, rhs.lt);
    const int lsize = static_cast<int>(coeffs.size());
    const int rsize = static_cast<int>(rhs.coeffs.size());
    int pos = 0;
    Complex temp(0, 0, workpre);

    for (int i = 0; i < len; i++) {
        mpc_set_zero_exact(temp);
        const int idx = nlt + i;
        if (idx >= lt && idx < lt + lsize) mpc_add_inplace(temp, coeffs[idx - lt]);
        if (idx >= rhs.lt && idx < rhs.lt + rsize) mpc_add_inplace(temp, rhs.coeffs[idx - rhs.lt]);
        if (i == pos && fast_lt_chop(temp, chop, chop_exp)) {
            pos++;
        } else {
            res[i - pos] = temp;
        }
    }
    if (pos >= choporder) return PolyLt(Complex(0, 0, workpre), len);

    return PolyLt(nlt + pos, std::move(res));
}

PolyLt PolyLt::operator-(const PolyLt& rhs) {
    const int len = static_cast<int>(coeffs.size());
    const mpfr_exp_t chop_exp = real_get_exp(chop);
    std::vector<Complex> res(len, Complex(0, 0, workpre));
    const int nlt = std::min(lt, rhs.lt);
    const int lsize = static_cast<int>(coeffs.size());
    const int rsize = static_cast<int>(rhs.coeffs.size());
    int pos = 0;
    Complex temp(0, 0, workpre);

    for (int i = 0; i < len; i++) {
        mpc_set_zero_exact(temp);
        const int idx = nlt + i;
        if (idx >= lt && idx < lt + lsize) mpc_add_inplace(temp, coeffs[idx - lt]);
        if (idx >= rhs.lt && idx < rhs.lt + rsize) mpc_sub_inplace(temp, rhs.coeffs[idx - rhs.lt]);
        if (i == pos && fast_lt_chop(temp, chop, chop_exp)) {
            pos++;
        } else {
            res[i - pos] = temp;
        }
    }
    if (pos >= choporder) return PolyLt(Complex(0, 0, workpre), len);

    return PolyLt(nlt + pos, std::move(res));
}

PolyLt PolyLt::operator-() const {
    PolyLt res = *this;
    for (size_t i = 0; i < res.coeffs.size(); i++) {
        mpc_neg(res.coeffs[i].backend().data(), res.coeffs[i].backend().data(), MPC_RNDNN);
    }
    return res;
}

// In-place operations
PolyLt& PolyLt::operator*=(const PolyLt& rhs) {
    *this = *this * rhs;
    return *this;
}

PolyLt& PolyLt::operator/=(const PolyLt& rhs) {
    *this = *this / rhs;
    return *this;
}

PolyLt& PolyLt::operator+=(const PolyLt& rhs) {
    *this = *this + rhs;
    return *this;
}

PolyLt& PolyLt::operator-=(const PolyLt& rhs) {
    *this = *this - rhs;
    return *this;
}

// Comparison operators (fast exponent-screened comparisons!)
bool PolyLt::operator==(const PolyLt& rhs) const {
    const mpfr_exp_t chop_exp = real_get_exp(chop);
    auto& sc = thread_mpc_scratch(mpc_prec_bits(coeffs[0]));
    mpc_sub(sc.t1, coeffs[0].backend().data(), rhs.coeffs[0].backend().data(), MPC_RNDNN);
    mpfr_exp_t z_exp;
    const bool rz = mpfr_zero_p(mpc_realref(sc.t1)) != 0;
    const bool iz = mpfr_zero_p(mpc_imagref(sc.t1)) != 0;
    if (rz && iz) return true;
    if (rz) z_exp = mpfr_get_exp(mpc_imagref(sc.t1));
    else if (iz) z_exp = mpfr_get_exp(mpc_realref(sc.t1));
    else z_exp = std::max(mpfr_get_exp(mpc_realref(sc.t1)), mpfr_get_exp(mpc_imagref(sc.t1)));
    if (z_exp <= chop_exp - 2) return true;
    if (z_exp >= chop_exp + 2) return false;
    mpc_abs(sc.r1, sc.t1, MPFR_RNDN);
    return mpfr_less_p(sc.r1, chop.backend().data()) != 0;
}

bool PolyLt::operator!=(const PolyLt& rhs) const {
    return !(*this == rhs);
}

bool PolyLt::operator<(const PolyLt& rhs) const {
    return fast_abs_gt(rhs.coeffs[0], coeffs[0]);
}

bool PolyLt::operator>(const PolyLt& rhs) const {
    return fast_abs_gt(coeffs[0], rhs.coeffs[0]);
}

// Derivative
PolyLt PolyLt::derivative() {
    int len = static_cast<int>(coeffs.size());
    const mpfr_exp_t chop_exp = real_get_exp(chop);
    std::vector<Complex> res(len, Complex(0, 0, workpre));
    if (lt == 0) {
        int pos = -1;
        for (int i = 1; i < len; i++) {
            if (!fast_lt_chop(coeffs[i], chop, chop_exp)) {
                pos = i;
                break;
            }
        }
        if (pos == -1) return PolyLt(0, std::move(res));

        for (int i = pos; i < len; i++) {
            res[i - pos] = coeffs[i];
            mpc_mul_ui_inplace(res[i - pos], static_cast<unsigned long>(i));
        }
        return PolyLt(pos - 1, std::move(res));
    } else {
        for (int i = 0; i < len; i++) {
            const long factor = static_cast<long>(i + lt);
            mpc_mul_si(res[i].backend().data(), coeffs[i].backend().data(), factor, MPC_RNDNN);
        }
        return PolyLt(lt - 1, std::move(res));
    }
}

Real abs(const PolyLt& p) {
    return abs(p.coeffs[0]);
}

std::ostream& operator<<(std::ostream& os, const PolyLt& p) {
    for (size_t i = 0; i < p.coeffs.size(); i++) {
        if (static_cast<int>(i) + p.lt == 0) {
            os << p.coeffs[i];
        } else if (static_cast<int>(i) + p.lt == 1) {
            os << p.coeffs[i] << "*eta";
        } else {
            os << p.coeffs[i] << "*eta^" << static_cast<int>(i) + p.lt;
        }
        if (i != p.coeffs.size() - 1) os << " + ";
    }
    return os;
}

} // namespace desolver
