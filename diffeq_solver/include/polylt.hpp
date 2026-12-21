#ifndef POLYLT_CPP
#define POLYLT_CPP

#include "polyrat.hpp"
#include "utils.hpp"

namespace desolver {

// defines a struct holding an int as leading term and a fixed length vector of coefficients
struct PolyLt {
    // Concurrent epsilon jobs can retry at different precisions.
    inline static thread_local int choporder = 10;
    inline static thread_local int workpre = 450;
    inline static thread_local Real chop = sparse_chop(workpre);

    static void set_workpre(int wp) {
        if (workpre == wp) return ;
        workpre = wp;
        chop = sparse_chop(workpre);
    }

    int lt;
    std::vector<Complex> coeffs;

    // default constructor
    PolyLt() : lt(0) {};
    // a constructor accept an int and a move vector of coefficients
    PolyLt(int lt, std::vector<Complex>&& coeff) : lt(lt), coeffs(std::move(coeff)) {};
    // a constructor accept an int as the leading term and a vector of coefficients
    // automatically remove leading zeros and assuming coeff is not all zero
    PolyLt(int lt, const std::vector<Complex>& coeff);
    // a constructor converting a Complex number to a LtPoly with lt = 0 and coeffs = {c}
    PolyLt(Complex c, int len = 1);

    // multiplication of two LtPolys, keep length of lhs
    PolyLt operator*(const PolyLt& rhs);
    // division of two LtPolys, keep length of lhs
    PolyLt operator/(const PolyLt& rhs);
    // addition of two LtPolys, keep length of lhs
    PolyLt operator+(const PolyLt& rhs);
    // subtraction of two LtPolys, keep length of lhs
    PolyLt operator-(const PolyLt& rhs);
    // negation of a LtPoly
    PolyLt operator-() const;

    // inplace multiplication of two LtPolys, keep length of lhs
    PolyLt& operator*=(const PolyLt& rhs);
    // inplace division of two LtPolys, keep length of lhs
    PolyLt& operator/=(const PolyLt& rhs);
    // inplace addition of two LtPolys, keep length of lhs
    PolyLt& operator+=(const PolyLt& rhs);
    // inplace subtraction of two LtPolys, keep length of lhs
    PolyLt& operator-=(const PolyLt& rhs);

    // functions below only work on the leading term
    // equal operator
    bool operator==(const PolyLt& rhs) const;
    // not equal operator
    bool operator!=(const PolyLt& rhs) const;
    // less than operator
    bool operator<(const PolyLt& rhs) const;
    // greater than operator
    bool operator>(const PolyLt& rhs) const;

    // derivative of a LtPoly
    PolyLt derivative();
};

// absolute value
Real abs(const PolyLt& p);
// overload cout operator to print the PolyLt
std::ostream& operator<<(std::ostream& os, const PolyLt& p);

} // namespace desolver

#endif // FROBENIUS_HPP
