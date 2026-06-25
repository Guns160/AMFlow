#include "polylt.hpp"

namespace desolver {

// Constructor implementation
PolyLt::PolyLt(int lt0, const std::vector<Complex>& coeff) {
    int pos = 0;
    int size = coeff.size();

    // remove the leading zeros using template comparison
    for (int i = 0; i < size; i++) {
        if (!is_zero(coeff[i], chop)) {
            pos = i;
            break;
        }
        if (i == size - 1) { // all zeros
            lt = 0;
            coeffs.resize(1, Complex(0));
            return;
        }
    }

    // pick out lt to lt + len with padded zeros
    coeffs.resize(size - pos, Complex(0));
    for (int i = 0; i < size - pos; i++) coeffs[i] = coeff[pos + i];
    lt = lt0 + pos;
}

PolyLt::PolyLt(Complex c, int len) {
    lt = 0;

    coeffs.resize(len, Complex(0));
    coeffs[0] = c;
}

// Arithmetic operations
PolyLt PolyLt::operator*(const PolyLt& rhs) {
    int len = coeffs.size();
    if (is_zero(coeffs[0], chop) || is_zero(rhs.coeffs[0], chop)) 
        return PolyLt(0, len);

    std::vector<Complex> res(len, Complex(0));
    int pos = 0;
    for (int i = 0; i < len; i++) {
        Complex temp = Complex(0);
        for (int j = 0; j < rhs.coeffs.size(); j++) {
            if (i - j < 0) break;
            temp += coeffs[i - j] * rhs.coeffs[j];
        }
        if (i == pos && is_zero(temp, chop)) {
            pos++;
        } else res[i - pos] = temp;
    }

    return PolyLt(lt + rhs.lt + pos, std::move(res));
}

PolyLt PolyLt::operator/(const PolyLt& rhs) {
    int len = coeffs.size();    
    if (is_zero(coeffs[0], chop)) return PolyLt(0, len);

    std::vector<Complex> res(len, Complex(0));
    int pos = 0;
    for (int i = 0; i < len; i++) {
        Complex temp = coeffs[i];
        for (int j = 1; j < rhs.coeffs.size(); j++) {
            if (i - j < 0) break;
            temp -= rhs.coeffs[j] * res[i - j];
        }
        temp /= rhs.coeffs[0];
        if (i == pos && is_zero(temp, chop)) { 
            pos++;
        } else res[i - pos] = temp;
    }

    return PolyLt(lt - rhs.lt + pos, res);
}

PolyLt PolyLt::operator+(const PolyLt& rhs) {
    int len = coeffs.size();
    std::vector<Complex> res(len, Complex(0));
    int nlt = std::min(lt, rhs.lt);
    int pos = 0;
    for (int i = 0; i < len; i++) {
        Complex temp = Complex(0);
        if (nlt + i >= lt && nlt + i < lt + int(coeffs.size())) temp += coeffs[nlt + i - lt];
        if (nlt + i >= rhs.lt && nlt + i < rhs.lt + int(rhs.coeffs.size())) temp += rhs.coeffs[nlt + i - rhs.lt];
        if (i == pos && is_zero(temp, chop)) {
            pos++;
        } else res[i - pos] = temp;
    }
    if (pos >= choporder) return PolyLt(0, len);

    return PolyLt(nlt + pos, std::move(res));
}

PolyLt PolyLt::operator-(const PolyLt& rhs) {
    int len = coeffs.size();
    std::vector<Complex> res(len, Complex(0));
    int nlt = std::min(lt, rhs.lt);
    int pos = 0;
    for (int i = 0; i < len; i++) {
        Complex temp = Complex(0);
        if (nlt + i >= lt && nlt + i < lt + int(coeffs.size())) temp += coeffs[nlt + i - lt];
        if (nlt + i >= rhs.lt && nlt + i < rhs.lt + int(rhs.coeffs.size())) temp -= rhs.coeffs[nlt + i - rhs.lt];
        if (i == pos && is_zero(temp, chop)) {
            pos++;
        } else res[i - pos] = temp; 
    }
    if (pos >= choporder) return PolyLt(0, len);

    return PolyLt(nlt + pos, std::move(res));
}

PolyLt PolyLt::operator-() const {
    PolyLt res = *this;
    for (int i = 0; i < res.coeffs.size(); i++) res.coeffs[i] = -res.coeffs[i];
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

// Comparison operators
bool PolyLt::operator==(const PolyLt& rhs) const {
    Complex diff = coeffs[0] - rhs.coeffs[0];
    return is_zero(diff, chop);
}

bool PolyLt::operator!=(const PolyLt& rhs) const {
    return !(*this == rhs);
}

bool PolyLt::operator<(const PolyLt& rhs) const {
    return abs(*this) < abs(rhs);
}

bool PolyLt::operator>(const PolyLt& rhs) const {
    return abs(*this) > abs(rhs);
}

// Derivative
PolyLt PolyLt::derivative() {
    int len = coeffs.size();
    std::vector<Complex> res(len, Complex(0));
    if (lt == 0) {
        int pos = -1;
        // search for the first non-zero coefficient
        for (int i = 1; i < len; i++) {
            if (!is_zero(coeffs[i], chop)) {
                pos = i;
                break;
            }
        }
        if (pos == -1) return PolyLt(0, std::move(res));

        for (int i = pos; i < len; i++) res[i - pos] = coeffs[i] * i;
        return PolyLt(pos - 1, std::move(res));
    } else {
        for (int i = 0; i < len; i++) res[i] = coeffs[i] * (i + lt);
        return PolyLt(lt - 1, std::move(res));
    }
}

// Absolute value
Real abs(const PolyLt& p) {
    return abs(p.coeffs[0]);
}

// Output operator
std::ostream& operator<<(std::ostream& os, const PolyLt& p) {
    for (int i = 0; i < p.coeffs.size(); i++) {
        if (i + p.lt == 0) {
            os << p.coeffs[i];
        } else if (i + p.lt == 1) {
            os << p.coeffs[i] << "*eta";
        } else {
            os << p.coeffs[i] << "*eta^" << i + p.lt;
        }
        if (i != p.coeffs.size() - 1) os << " + ";
    }
    return os;
}

} // namespace desolver
