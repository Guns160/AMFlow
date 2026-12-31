#include <cstring>
#include "io.hpp"
#include "polyrat.hpp"

namespace desolver {

// Skip any digits after backtick, Skip * and I characters, Convert ^ to e
Complex parse_complex(const std::string& str, int precision) {
    size_t pos = 0;
    size_t len = str.size();
    std::string real_part, imag_part;

    // Parse real part until we find a sign that's not part of exponent
    while (pos < len) {
        char c = str[pos];
        if (std::isspace(c) || c == '\\' || c == '\n' || c == '*') {
            pos++;
            continue;
        }
        
        // Check for sign that separates real and imaginary parts (not following 'e' for exponent notation)
        if ((c == '+' || c == '-') && !real_part.empty() && real_part.back() != 'e' && real_part.back() != 'E') {
            break;
        } else if (c == 'I' || c == 'i') {
            // Handle cases where no real part is given, e.g., "3I" or "-2.5I"
            if (real_part.empty() || real_part == "+" || real_part == "-") {
                imag_part = real_part + "1"; // Implicit coefficient of 1
                real_part = "0";
            } else {
                imag_part = real_part;
                real_part = "0";
            }
            pos++;
            
            // Skip whitespaces after 'I'
            while (pos < len && (std::isspace(str[pos]) || str[pos] == '\\' || str[pos] == '\n')) pos++;
            if (pos == len) {
                return Complex(real_part, imag_part, precision);
            } else {
                throw std::invalid_argument("parse_complex: input complex number " + str + " not in a + b*I format");
            }
        } else if (c == '`') {
            while (pos < len && (str[pos] == '`' || isdigit(str[pos]) || str[pos] == '.')) pos++;
            continue;
        } else if (c == '^') {
            real_part += 'e';
        } else real_part += c;
        pos++;
    }

    // If we found a separator, parse the imaginary part (everything after the sign)
    while (pos < len) {
        char c = str[pos];
        if (std::isspace(c) || c == '\\' || c == '\n' || c == '*' || c == 'I' || c == 'i') {
            pos++;
            continue;
        }

        if (c == '`') {
            while (pos < len && (str[pos] == '`' || isdigit(str[pos]) || str[pos] == '.')) pos++;
            continue;
        } else if (c == '^') {
            imag_part += 'e';
        } else imag_part += c;
        pos++;
    }
    
    if (real_part.empty()) real_part = "0";
    if (imag_part.empty()) imag_part = "0";
    return Complex(real_part, imag_part, precision);
}

// Helper function to format Complex number in Mathematica style (Phase-2: zero-copy mpfr_asprintf)
static inline void format_mpfr_mma(std::ostream& os, const mpfr_t val, int digits) {
    if (mpfr_zero_p(val)) {
        os << '0';
        return;
    }
    char* buf = nullptr;
    int len = mpfr_asprintf(&buf, "%.*Re", digits, val);
    if (len < 0 || !buf) {
        os << '0';
        return;
    }
    const char* epos = std::strchr(buf, 'e');
    if (epos) {
        os.write(buf, epos - buf);
        os << '`' << digits << ".*^" << (epos + 1);
    } else {
        os.write(buf, len);
        os << '`' << digits << '.';
    }
    mpfr_free_str(buf);
}

void print_complex(std::ostream& os, const Complex& c) {
    const int digits = static_cast<int>(os.precision());
    const auto* p = c.backend().data();
    format_mpfr_mma(os, mpc_realref(p), digits);
    if (mpfr_sgn(mpc_imagref(p)) >= 0) os << '+';
    format_mpfr_mma(os, mpc_imagref(p), digits);
    os << "*I";
}


std::vector<Rational> parse_pattern(const std::vector<std::string>& pattern_str, 
    const std::unordered_map<std::string, Rational>& rules, const std::string& var) {
    std::vector<Rational> pattern(pattern_str.size());
    PolyRat num, den;
    for (size_t i = 0; i < pattern_str.size(); i++) {
        parseExpression(pattern_str[i], num, den, rules, var);
        pattern[i] = num[0] / den[0];
    }
    return pattern;
}

std::vector<Region> parse_region(const std::vector<std::string>& region_str, 
    const std::unordered_map<std::string, Rational>& rules, const std::string& var) {
    size_t len = region_str.size() / 2; 
    std::vector<Region> region(len);
    PolyRat num, den;
    for (size_t i = 0; i < len; i++) {
        parseExpression(region_str[2 * i], num, den, rules, var);
        region[i].first = num[0] / den[0];
        region[i].second = std::stoi(region_str[2 * i + 1]) - 1; // convert to 0-based index
    }
    return region;
}


Complex parse_point(const std::string& point_str, int wkpre) {
    std::string striped = "";
    // drop whitespace and new lines
    for (char c : point_str) {
        if (!std::isspace(c) && c != '\\' && c != '\n') {
            striped += c;
        }
    }

    if (striped.find("/") != std::string::npos) {
        std::unordered_map<std::string, Rational> rules;
        PolyRat num, den;
        parseExpression(striped, num, den, rules, "I");
        if (num.size() > 2 || den.size() > 1) {
            throw std::invalid_argument("parse_point: input rational point not in a + b*I format");
        }
        Rational real = num[0] / den[0], imag = 0;
        if (num.size() == 2) imag = num[1] / den[0];
        return Complex(real, imag, wkpre);
    } else {
        return parse_complex(striped, wkpre);
    }
}

std::vector<Complex> parse_bc(const std::vector<std::string>& bc_str, int wkpre) {
    std::vector<Complex> bc(bc_str.size());
    for (size_t i = 0; i < bc_str.size(); i++) {
        bc[i] = parse_complex(bc_str[i], wkpre);
    }
    return bc;
}

Mat<BCSslim> parse_bexp(const std::vector<std::vector<std::vector<std::string>>>& bexp_str, int wkpre) {
    Mat<BCSslim> bexp(bexp_str.size());
    for (size_t i = 0; i < bexp_str.size(); i++) {
        bexp[i].reserve(bexp_str[i].size());
        for (size_t j = 0; j < bexp_str[i].size(); j++) {
            if (bexp_str[i][j].size() % 2 != 0) {
                throw std::invalid_argument("parse_bexp: boundary expansion should be {order, value, order, value, ...}.");
            }
            BCSslim bc;
            for (size_t k = 0; k < bexp_str[i][j].size(); k += 2) {
                int ord = std::stoi(bexp_str[i][j][k]);
                Complex val = parse_complex(bexp_str[i][j][k + 1], wkpre);
                auto it = bc.find(ord);
                if (it == bc.end()) {
                    bc.emplace(ord, std::move(val));
                } else {
                    it->second += val;
                }
            }
            bexp[i].push_back(bc);
        }
    }
    return bexp;
}

Mat<BCS> parse_general_bexp(const std::vector<std::vector<std::vector<std::string>>>& gexp_str, int wkpre) {
    Mat<BCS> gexp(gexp_str.size());
    for (size_t i = 0; i < gexp_str.size(); i++) {
        gexp[i].reserve(gexp_str[i].size());
        for (size_t j = 0; j < gexp_str[i].size(); j++) {
            if (gexp_str[i][j].size() % 3 != 0) {
                throw std::invalid_argument("parse_general_bexp: general boundary expansion should be {log, order, value, log, order, value, ...}.");
            }
            BCS bc;
            for (size_t k = 0; k < gexp_str[i][j].size(); k += 3) {
                std::pair<int, int> key = {std::stoi(gexp_str[i][j][k]), std::stoi(gexp_str[i][j][k + 1])};
                bc[key] = parse_complex(gexp_str[i][j][k + 2], wkpre);
            }
            gexp[i].push_back(bc);
        }
    }
    return gexp;
}

} // namespace desolver
