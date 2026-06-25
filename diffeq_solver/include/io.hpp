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


// Recursive parser and evaluator
template<typename T>
class Parser {
    // Type for polynomial: map from power -> coefficient
    using Coeff = std::unordered_map<int, T>;

    std::string_view s;
    const std::unordered_map<std::string, T>* rules; // Rules for substitution
    std::string_view var; // Variable name, default is "eta"

    size_t pos = 0; // Current position in the string
    bool single_term = true; // True if we are parsing a single term
    Coeff denom = {{0, T(1)}}; // Default denominator is 1

public:
    Parser(const std::string& s, const std::unordered_map<std::string, T>& rules, 
        const std::string& var) : s(s), rules(&rules), var(var) {}

    // Parse full expression
    Coeff parse() {
        return parse_addsub();
    }

    // Get the denominator
    Coeff get_denominator() {
        return denom;
    }

private:
    // Parse addition and subtraction
    Coeff parse_addsub() {
        single_term = true;
        Coeff lhs = parse_muldiv();

        while (pos < s.size()) {
            if (s[pos] == '+') {
                single_term = false;
                ++pos;
                Coeff rhs = parse_muldiv();
                for (auto& term : rhs) lhs[term.first] += term.second;
            } else if (s[pos] == '-') {
                single_term = false;
                ++pos;
                Coeff rhs = parse_muldiv();
                for (auto& term : rhs) lhs[term.first] -= term.second;
            } else if (s[pos] == ')') {
                break;
            } else {
                throw std::invalid_argument("parse_addsub: Unreachable error in parser.");
            }
        }
        single_term = true;
        return lhs;
    }

    // Parse multiplication and division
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

    // Parse single factor: number, eta, parentheses
    Coeff parse_factor() {
        if (pos >= s.size()) return {};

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
            for (auto& term : factor) term.second = -term.second;
            return factor;
        } else if (std::isdigit(s[pos]) || s[pos] == '.') {
            T value = parse_number();
            int exponent = parse_exponent();
            return {{0, power(value, exponent)}};
        } else if (s.substr(pos, var.size()) == var) {
            pos += var.size();
            int exponent = parse_exponent();
            if (exponent < 0) return divide({{0, T(1)}}, {{-exponent, T(1)}});
            else return {{exponent, T(1)}};
        } else if (s.substr(pos, 1) == "I" && (pos + 1 == s.size() || !std::isalpha(s[pos+1]))) {
            pos += 1;
            int exponent = parse_exponent();
            if constexpr (std::is_same_v<T, ComRat>) {
                 return {{0, power(T(0, 1, 1), exponent)}};
            } else {
                 throw std::invalid_argument("parse_factor: Imaginary unit 'I' not supported for this type.");
            }
        } else {
            for (auto& rule : *rules) {
                if (s.substr(pos, rule.first.size()) == rule.first) {
                    pos += rule.first.size();
                    int exponent = parse_exponent();
                    return {{0, power(rule.second, exponent)}};
                }
            }
        }

        size_t start = (pos > 10) ? pos - 10 : 0;
        size_t len = std::min(s.size() - start, (size_t)21);
        throw std::invalid_argument("parse_factor: Unexpected expression near context: ... " + 
            std::string(s.substr(start, len)) + " ...");
        return {};
    }

    // Parse ^... or ^(...) to an integer power
    int parse_exponent() {
        int exponent = 1;
        if (pos < s.size() && s[pos] == '^') {
            ++pos;

            if (s[pos] == '(') {
                ++pos;
                size_t len = 0;
                exponent = std::stoi(&s[pos], &len);
                pos += len;
                if (s[pos] == ')') ++pos;
                return exponent;
            }

            size_t len = 0;
            exponent = std::stoi(&s[pos], &len);
            pos += len;
        }
        return exponent;
    }

    // Parse a real number to a multi-precision Int
    T parse_number() {
        std::string number;
        while (pos < s.size() && (std::isdigit(s[pos]) || s[pos] == '.')) {
            number += s[pos];
            ++pos;
        }
        if constexpr (std::is_same_v<T, Rational>) {
            return Rational(number);
        } else {
            return T(number);
        }
    }

    // Multiply two polynomials
    Coeff multiply(const Coeff& a, const Coeff& b) {
        Coeff result;
        for (auto& t1 : a) {
            for (auto& t2 : b) {
                result[t1.first + t2.first] += t1.second * t2.second;
            }
        }
        return result;
    }

    // Divide two polynomials
    Coeff divide(const Coeff& a, const Coeff& b) {
        if (denom != Coeff({{0, T(1)}})) {
            throw std::invalid_argument("parseExpression: Multiple divisions not supported yet. "
                "Please sort the input as numerator / denominator.");
        }
        if (b.size() != 1 || b.begin()->first != 0) {
            if (single_term) {
                denom = b;
                return a;
            } else {
                throw std::invalid_argument("parseExpression: Sums of rational functions not supported yet. "
                    "Please sort the input as numerator / denominator.");
            }
        }
        T value = b.begin()->second;
        Coeff result;
        for (auto& t : a) result[t.first] = t.second / value;
        return result;
    }

    // Compute polynomial raised to an integer power
    Coeff power(const Coeff& poly, int exponent) {
        if (exponent < 0) {
            return divide({{0, T(1)}}, power(poly, -exponent));
        }

        Coeff result = {{0, T(1)}};
        Coeff base = poly;
        if (exponent == 0) return result;
        if (exponent == 1) return base;
        while (exponent > 0) {
            if (exponent % 2 == 1) result = multiply(result, base);
            if (exponent == 1) break;
            base = multiply(base, base);
            exponent /= 2;
        }
        return result;
    }
    
    // Compute T raised to an integer power
    T power(T base, int exponent) {
        if (exponent < 0) {
            return T(1) / power(base, -exponent);
        }

        T result = T(1);
        if (exponent == 0) return result;
        if (exponent == 1) return base;
        while (exponent > 0) {
            if (exponent % 2 == 1) result = result * base;
            if (exponent == 1) break;
            base = base * base;
            exponent /= 2;
        }
        return result;
    }

};

// Main function to parse numerator and denominator
template<typename T>
void parseExpression(const std::string& expr, std::vector<T>& numCoeffs, std::vector<T>& denomCoeffs,
    const std::unordered_map<std::string, T>& rules, const std::string& var) {

    Parser<T> cell(expr, rules, var);
    auto num = cell.parse();
    auto den = cell.get_denominator();

    int maxPower = 0;
    for (auto& t : den) maxPower = std::max(maxPower, t.first);
    denomCoeffs.assign(maxPower + 1, T(0));
    for (auto& t : den) denomCoeffs[t.first] = t.second;
    T norm = make_primitive(denomCoeffs);
    
    maxPower = 0;
    for (auto& t : num) maxPower = std::max(maxPower, t.first);
    numCoeffs.assign(maxPower + 1, T(0));
    for (auto& t : num) numCoeffs[t.first] = t.second * norm;
}

} // namespace desolver

#endif // IO_HPP