#ifndef IO_HPP
#define IO_HPP  

#include <unordered_map>

#include "polyrat.hpp"
#include "utils.hpp"

namespace desolver{

// Parse a MMA style complex number from a string
Complex parse_complex(const std::string& str, int precision) ;
// Helper function to format Complex number in Mathematica style
void print_complex(std::ostream& os, const Complex& c) ;

// Parse pattern as rational numbers
std::vector<Rational> parse_pattern(const std::vector<std::string>& pattern_str, 
    const std::unordered_map<std::string, Rational>& rules, const std::string& var = "eta") ;
// Parse behavior as {Rational, int} pairs
std::vector<Region> parse_region(const std::vector<std::string>& region_str, 
    const std::unordered_map<std::string, Rational>& rules, const std::string& var = "eta") ;

// Helper function to parse a point from a string, convert rational to complex
Complex parse_point(const std::string& point_str, int wkpre) ;
// Parse boundary values
std::vector<Complex> parse_bc(const std::vector<std::string>& bc_str, int wkpre) ;
// Parse boundary expansions
Mat<BCSslim> parse_bexp(const std::vector<std::vector<std::vector<std::string>>>& bexp_str, int wkpre) ;
// Parse general boundary expansions
Mat<BCS> parse_general_bexp(const std::vector<std::vector<std::vector<std::string>>>& gexp_str, int wkpre) ;


// helper: skip whitespace
inline void skipWhitespace(std::istream& in) {
    while (std::isspace(in.peek()) || in.peek() == '\\' || in.peek() == '\n') in.get();
}

// Core recursive parser, Mathematica style, parse into nested vectors of strings
template<typename T>
void parseNested(std::istream& in, T& out) {
    skipWhitespace(in);

    if constexpr (std::is_same_v<T, std::string>) {
        // ------------------ Base Case ------------------
        std::string val;
        char c;
        while (in.peek() != ',' && in.peek() != '}' && in.get(c)) {
            if (std::isspace(c) || c == '\n' || c == '\\') continue;
            val += c;
        }
        out = std::move(val);
    }
    else {
        // ------------------ Recursive Case ------------------
        static_assert(!std::is_same_v<T, std::string>, "Nested vectors of types other than strings are not supported.");
        if (in.get() != '{') throw std::invalid_argument("parseNested: Expected '{' as scoping symbol or unmatched list shape");
        bool first = true;
        while (true) {
            skipWhitespace(in);
            if (in.peek() == '}') { in.get(); break; }
            if (!first) {
                if (in.get() != ',') throw std::invalid_argument("parseNested: Expected ',' as separator");
                skipWhitespace(in);
            }
            first = false;

            typename T::value_type tmp;
            parseNested(in, tmp); // recurse down one level
            out.push_back(std::move(tmp));
        }
    }
}

template<typename T>
inline std::ostream& operator<<(std::ostream& os, const std::vector<T>& poly) {
    for (size_t i = 0; i < poly.size(); i++) {
        if (i == 0) {
            os << poly[i];
        } else if (i == 1) {
            os << poly[i] << "*eta";
        } else {
            os << poly[i] << "*eta^" << i;
        }
        if (i != poly.size() - 1) os << " + ";
    }
    return os;
}

// Generic recursive printer, Mathematica style
template<typename T>
void printNested(std::ostream& out, const T& value) {
    if constexpr (std::is_same_v<T, Complex>) {
        print_complex(out, value);
    } else if constexpr (std::is_same_v<T, int>) {
        out << value;
    } else if constexpr (std::is_same_v<T, std::string>) {
        out << value;
    }else {
        static_assert(!std::is_same_v<T, Complex>, "Nested vectors of types other than Complex, Int and String are not supported.");
        out << '{';
        bool first = true;
        for (const auto& elem : value) {
            if (!first) out << ", ";
            first = false;
            printNested(out, elem); // recurse down one level
        }
        out << '}';
    }
    return ;
}


// Recursive parser and evaluator (Phase-2: dense std::vector<T> polynomials, zero hash-bucket churn)
template<typename T>
class Parser {
    using Coeff = std::vector<T>;

    std::string_view s;
    const std::unordered_map<std::string, T>* rules; // Rules for substitution
    std::string_view var; // Variable name, default is "eta"

    size_t pos = 0; // Current position in the string
    bool single_term = true; // True if we are parsing a single term
    Coeff denom = {T(1)}; // Default denominator is 1
    bool has_custom_denom = false;

public:
    Parser(const std::string& s, const std::unordered_map<std::string, T>& rules,
        const std::string& var) : s(s), rules(&rules), var(var) {}

    Coeff parse() {
        return parse_addsub();
    }

    Coeff get_denominator() {
        return denom;
    }

private:
    static inline void trim_poly(Coeff& p) {
        while (p.size() > 1 && p.back() == T(0)) p.pop_back();
        if (p.empty()) p.push_back(T(0));
    }

    static inline void add_inplace(Coeff& lhs, const Coeff& rhs) {
        if (rhs.size() > lhs.size()) lhs.resize(rhs.size(), T(0));
        for (size_t i = 0; i < rhs.size(); ++i) {
            if (rhs[i] != T(0)) lhs[i] += rhs[i];
        }
        trim_poly(lhs);
    }

    static inline void sub_inplace(Coeff& lhs, const Coeff& rhs) {
        if (rhs.size() > lhs.size()) lhs.resize(rhs.size(), T(0));
        for (size_t i = 0; i < rhs.size(); ++i) {
            if (rhs[i] != T(0)) lhs[i] -= rhs[i];
        }
        trim_poly(lhs);
    }

    Coeff parse_addsub() {
        single_term = true;
        Coeff lhs = parse_muldiv();

        while (pos < s.size()) {
            if (s[pos] == '+') {
                single_term = false;
                ++pos;
                Coeff rhs = parse_muldiv();
                add_inplace(lhs, rhs);
            } else if (s[pos] == '-') {
                single_term = false;
                ++pos;
                Coeff rhs = parse_muldiv();
                sub_inplace(lhs, rhs);
            } else if (s[pos] == ')') {
                break;
            } else {
                throw std::invalid_argument("parse_addsub: Unreachable error in parser.");
            }
        }
        single_term = true;
        return lhs;
    }

    Coeff parse_muldiv() {
        Coeff lhs = parse_factor();

        while (pos < s.size()) {
            if (s[pos] == '*') {
                ++pos;
                Coeff rhs = parse_factor();
                lhs = multiply(lhs, rhs);
            } else if (s[pos] == '/') {
                ++pos;
                Coeff rhs = parse_factor();
                lhs = divide(lhs, rhs);
            } else if (s[pos] == '+' || s[pos] == '-' || s[pos] == ')') {
                break;
            } else {
                Coeff rhs = parse_factor();
                lhs = multiply(lhs, rhs);
            }
        }
        return lhs;
    }

    Coeff parse_factor() {
        if (pos >= s.size()) return {T(0)};

        if (s[pos] == '(') {
            ++pos;
            Coeff inside = parse_addsub();
            if (pos < s.size() && s[pos] == ')') ++pos;
            int exponent = parse_exponent();
            return power(inside, exponent);
        } else if (s[pos] == '+') {
            ++pos;
            return parse_factor();
        } else if (s[pos] == '-') {
            ++pos;
            Coeff factor = parse_factor();
            for (auto& c : factor) c = -c;
            return factor;
        } else if (std::isdigit(static_cast<unsigned char>(s[pos])) || s[pos] == '.') {
            T value = parse_number();
            int exponent = parse_exponent();
            return {power(value, exponent)};
        } else if (s.substr(pos, var.size()) == var) {
            pos += var.size();
            int exponent = parse_exponent();
            if (exponent < 0) {
                Coeff d(static_cast<size_t>(-exponent) + 1, T(0));
                d[static_cast<size_t>(-exponent)] = T(1);
                return divide({T(1)}, d);
            }
            Coeff p(static_cast<size_t>(exponent) + 1, T(0));
            p[static_cast<size_t>(exponent)] = T(1);
            return p;
        } else if (s[pos] == 'I' && (pos + 1 == s.size() || !std::isalpha(static_cast<unsigned char>(s[pos + 1])))) {
            pos += 1;
            int exponent = parse_exponent();
            if constexpr (std::is_same_v<T, ComRat>) {
                return {power(T(0, 1, 1), exponent)};
            } else {
                throw std::invalid_argument("parse_factor: Imaginary unit 'I' not supported for this type.");
            }
        } else {
            for (const auto& rule : *rules) {
                if (s.substr(pos, rule.first.size()) == rule.first) {
                    pos += rule.first.size();
                    int exponent = parse_exponent();
                    return {power(rule.second, exponent)};
                }
            }
        }

        size_t start = (pos > 10) ? pos - 10 : 0;
        size_t len = std::min(s.size() - start, (size_t)21);
        throw std::invalid_argument("parse_factor: Unexpected expression near context: ... " +
            std::string(s.substr(start, len)) + " ...");
    }

    int parse_exponent() {
        int exponent = 1;
        if (pos < s.size() && s[pos] == '^') {
            ++pos;
            bool has_paren = (pos < s.size() && s[pos] == '(');
            if (has_paren) ++pos;
            int sign = 1;
            if (pos < s.size() && s[pos] == '-') { sign = -1; ++pos; }
            else if (pos < s.size() && s[pos] == '+') { ++pos; }
            int val = 0;
            while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) {
                val = val * 10 + (s[pos] - '0');
                ++pos;
            }
            exponent = sign * val;
            if (has_paren && pos < s.size() && s[pos] == ')') ++pos;
        }
        return exponent;
    }

    T parse_number() {
        size_t start = pos;
        while (pos < s.size() && (std::isdigit(static_cast<unsigned char>(s[pos])) || s[pos] == '.')) {
            ++pos;
        }
        std::string number(s.substr(start, pos - start));
        if constexpr (std::is_same_v<T, Rational>) {
            return Rational(number);
        } else {
            return T(number);
        }
    }

    Coeff multiply(const Coeff& a, const Coeff& b) {
        if ((a.size() == 1 && a[0] == T(0)) || (b.size() == 1 && b[0] == T(0))) return {T(0)};
        if (a.size() == 1) {
            Coeff res = b;
            for (auto& c : res) if (c != T(0)) c = c * a[0];
            trim_poly(res);
            return res;
        }
        if (b.size() == 1) {
            Coeff res = a;
            for (auto& c : res) if (c != T(0)) c = c * b[0];
            trim_poly(res);
            return res;
        }
        Coeff result(a.size() + b.size() - 1, T(0));
        for (size_t i = 0; i < a.size(); ++i) {
            if (a[i] == T(0)) continue;
            for (size_t j = 0; j < b.size(); ++j) {
                if (b[j] == T(0)) continue;
                result[i + j] += a[i] * b[j];
            }
        }
        trim_poly(result);
        return result;
    }

    Coeff divide(const Coeff& a, const Coeff& b) {
        if (has_custom_denom) {
            throw std::invalid_argument("parseExpression: Multiple divisions not supported yet. "
                "Please sort the input as numerator / denominator.");
        }
        if (b.size() > 1) {
            if (single_term) {
                denom = b;
                has_custom_denom = true;
                return a;
            } else {
                throw std::invalid_argument("parseExpression: Sums of rational functions not supported yet. "
                    "Please sort the input as numerator / denominator.");
            }
        }
        const T& value = b[0];
        Coeff result = a;
        for (auto& c : result) if (c != T(0)) c = c / value;
        return result;
    }

    Coeff power(const Coeff& poly, int exponent) {
        if (exponent < 0) {
            return divide({T(1)}, power(poly, -exponent));
        }
        if (exponent == 0) return {T(1)};
        if (exponent == 1) return poly;
        Coeff result = {T(1)};
        Coeff base = poly;
        while (exponent > 0) {
            if (exponent & 1) result = multiply(result, base);
            if (exponent == 1) break;
            base = multiply(base, base);
            exponent >>= 1;
        }
        return result;
    }

    T power(T base, int exponent) {
        if (exponent < 0) return T(1) / power(base, -exponent);
        if (exponent == 0) return T(1);
        if (exponent == 1) return base;
        T result = T(1);
        while (exponent > 0) {
            if (exponent & 1) result = result * base;
            if (exponent == 1) break;
            base = base * base;
            exponent >>= 1;
        }
        return result;
    }
};

// Main function to parse numerator and denominator
template<typename T>
void parseExpression(const std::string& expr, std::vector<T>& numCoeffs, std::vector<T>& denomCoeffs,
    const std::unordered_map<std::string, T>& rules, const std::string& var) {
    // Fast-path for literal "0" (80%+ of entries in sparse DE matrices!)
    if (expr.size() == 1 && expr[0] == '0') {
        numCoeffs.assign(1, T(0));
        denomCoeffs.assign(1, T(1));
        return;
    }

    Parser<T> cell(expr, rules, var);
    numCoeffs = cell.parse();
    denomCoeffs = cell.get_denominator();

    T norm = make_primitive(denomCoeffs);
    if (norm != T(1)) {
        for (auto& c : numCoeffs) {
            if (c != T(0)) c = c * norm;
        }
    }
}

} // namespace desolver

#endif // IO_HPP