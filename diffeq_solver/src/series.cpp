#include "series.hpp"
#include "io.hpp"

namespace desolver {

void RegSer::sum(const Complex& x2, std::vector<Complex>& res) {
    int workpre = point.precision();
    res.resize(regser.size(), Complex(0, 0, workpre));
    Complex dis = x2 - point;
    
    for (int i = 0; i < regser.size(); i++) {
        // sum each series with Horner's method
        res[i] = regser[i].back();
        for (int j = int(regser[i].size()) - 2; j >= 0; j--) {
            res[i] = res[i] * dis + regser[i][j];
        }
    }
    return ;
}

void RegSer::integrate(const Complex& x2, std::vector<Complex>& res) {
    int workpre = point.precision();
    Real chop = compare_chop(workpre);
    res.resize(regser.size());
    for (int i = 0; i < regser.size(); i++) res[i] = Complex(0, 0, workpre);

    Complex dis = x2 - point;
    if (is_zero(dis, chop)) return ;
    for (int i = 0; i < regser.size(); i++) {
        // sum each series with Horner's method         
        res[i] = regser[i].back() / (regser[i].size());
        for (int j = int(regser[i].size()) - 2; j >= 0; j--) {
            res[i] = res[i] * dis + regser[i][j] / (j + 1);   
        }
        res[i] *= dis;
    }
    return ;
}

void RegSer::rescale(std::vector<int>& block, const std::vector<Complex>& lambda_powers) {
    for (int i = 0; i < block.size(); i++) {
        int index = block[i];
        for (int j = 0; j < regser[index].size(); j++) {
            regser[index][j] /= lambda_powers[j];
        }
    }
    return ;
}

void AsySer::sum(const Complex& x2, std::vector<Complex>& res, int prescription) {
    int workpre = point.precision();
    res.resize(asyser.size());
    for (int i = 0; i < asyser.size(); i++) res[i] = Complex(0, 0, workpre);
    Complex dis = x2 - point;

    for (int i = 0; i < asyser.size(); i++) {
        for (int j = 0; j < asyser[i].size(); j++) {
            Complex log_term = Complex(0, 0, workpre);
            for (int k = 0; k < asyser[i][j].size(); k++) {
                // sum each series with Horner's method
                Complex value = asyser[i][j][k].back();
                for (int l = asyser[i][j][k].size() - 2; l >= 0; l--) {
                    value = value * dis + asyser[i][j][k][l];
                }
                log_term += value * pow(mylog(dis, prescription), k);
            }
            res[i] += log_term * mypow(dis, (Complex)behaviors[i][j].first, prescription);
        }
    }

    return ;
}

// only checks for eta^(-1) coefficients
int AsySer::integrate(const Complex& x2, std::vector<Complex>& res, int prescription) {
    int workpre = point.precision();
    Real chop = compare_chop(workpre);
    int n_mi = asyser.size();
    res.resize(asyser.size());
    for (int i = 0; i < asyser.size(); i++) res[i] = Complex(0, 0, workpre);
    Complex dis = x2 - point;
    if (is_zero(dis, chop)) return 0;

    int order = asyser[0][0][0].size();
    Real tolerance = sparse_chop(static_cast<int>(order / 3.33 * 0.8)); // for testing spurious divergent series

    // find the minimum exponents and their extras orders
    std::vector<int> extras;
    std::vector<Rational> mins;
    for (int i = 0; i < n_mi; i++) {
        for (int j = 0; j < asyser[i].size(); j++) {
            bool found = false;
            for (int k = 0; k < mins.size(); k++) {
                Rational diff = behaviors[i][j].first - mins[k];
                if (is_integer(diff)) {
                    found = true;
                    if (diff < 0) {
                        mins[k] = behaviors[i][j].first;
                    }
                    extras[k] = std::max(extras[k], abs((int)diff));
                    break;
                }
            }
            if (!found) {
                mins.push_back(behaviors[i][j].first);
                extras.push_back(0);
            }
        }
    }

    std::vector<std::vector<std::vector<Complex>>> int_map(mins.size());
    std::vector<Complex> powers(order); 
    powers[0] = dis;
    for (int i = 1; i < order; i++) powers[i] = powers[i - 1] * dis;
    for (int i = 0; i < mins.size(); i++) {
        int_map[i] = std::vector<std::vector<Complex>>();
        int_map[i].push_back(powers);
        for (int j = 0; j < extras[i]; j++) int_map[i][0].push_back(int_map[i][0].back() * dis);
        for (int j = 0; j < int_map[i][0].size(); j++) {
            if (j + 1 + mins[i] == 0) int_map[i][0][j] = Complex(0, 0, workpre);
            else int_map[i][0][j] /= (j + 1 + mins[i]);
        }
    }

    for (int i = 0; i < asyser.size(); i++) {
        for (int j = 0; j < asyser[i].size(); j++) {
            Complex region_value = 0;
            int index = 0;
            int diff = 0;
            // find the corresponding integral map
            for (int k = 0; k < mins.size(); k++) {
                Rational differ = behaviors[i][j].first - mins[k];
                if (is_integer(differ)) {
                    index = k;
                    diff = (int)differ;
                    break;
                }
            }

            std::vector<std::vector<Complex>>& int_nk = int_map[index];
            for (int k = 0; k < asyser[i][j].size(); k++) {
                if (k >= int_nk.size()) {
                    // compute integrals up to log^k
                    std::vector<Complex> new_int(int_nk[0].size());
                    for (int n = 0; n < int_nk[0].size(); n++) {
                        if (n + 1 + mins[index] == 0) new_int[n] = Complex(0, 0, workpre);
                        else new_int[n] = int_nk[0][n] * pow(mylog(dis, prescription), k) - int_nk[k - 1][n] * k / (n + 1 + mins[index]);
                    }
                    int_nk.push_back(new_int);
                }
        
                for (int n = 0; n < order; n++) {
                    if (n + behaviors[i][j].first + 1 == 0) {
                        if (is_zero(asyser[i][j][k][n], tolerance)) continue; // skip the divergent part
                        else {
                            mhandler << "Warning: Divergent term eta^(-1) with coefficient "
                                << asyser[i][j][k][n] << "encountered. " << std::endl;
                            return -1;
                        }
                    }
                    region_value += asyser[i][j][k][n] * int_nk[k][n + diff];
                }
            }
            res[i] += region_value * mypow(dis, (Complex)mins[index], prescription);
        }
    }

    return 0;
}

void AsySer::rescale(std::vector<int>& block, const std::vector<Complex>& lambda_powers) {
    for (int i = 0; i < block.size(); i++) {
        int index = block[i];
        for (int j = 0; j < asyser[index].size(); j++) {
            Complex a = pow(lambda_powers[1], behaviors[index][j].first); // a = lambda^(mu)
            Complex b = log(lambda_powers[1]); // b = ln(lambda)
            for (int n = 0; n < asyser[index][j][0].size(); n++) {
                int last = asyser[index][j].size() - 1;
                for (int k = 0; k < last; k++) {
                    for (int l = last - 1; l >= k; l--) {
                        asyser[index][j][l][n] = asyser[index][j][l][n] - asyser[index][j][l + 1][n] * b;
                    }
                }
                for (int k = 0; k < last + 1; k++) {
                    asyser[index][j][k][n] /= a * lambda_powers[n]; // multiply by lambda^(n+mu)
                }
            }
        }
    }
    return ;
}

void rescale_nh(std::vector<Complex>& nh, Region block_beh, int blen, const std::vector<Complex>& lambda_powers) {
    Complex a = pow(lambda_powers[1], block_beh.first); // a = lambda^(mu)
    Complex b = log(lambda_powers[1]); // b = ln(lambda)
    int logk = block_beh.second;
    int olen = blen * (1 + logk);
    for (int m = 0; m < blen; m++) {
        for (int n = 0; n < nh.size() / olen; n++) {
            int offset = n * olen;
            for (int k = 0; k < logk; k++) {
                for (int l = logk - 1; l >= k; l--) {
                    // logs are in reverse order
                    int first = m + (logk - l) * blen;
                    nh[offset + first] = nh[offset + first] + nh[offset + first - blen] * b;
                }
            }
            for (int k = 0; k < logk + 1; k++) {
                // multiply by lambda^(n-1+mu)
                if (n == 0) {
                    nh[offset + m + k * blen] *= a / lambda_powers[1];
                } else {
                    nh[offset + m + k * blen] *= a * lambda_powers[n - 1]; 
                }
            }
        }
    }
}

// sum the series of bb. bb size is of blen*(1+logk)*(totalorder+1)
std::vector<Complex> bbsum(Complex& x1, Complex& x2, Complex& mu, int blen, int logk, int totalorder, 
    std::vector<Complex>& bb, int prescription) {
    int workpre = x1.precision();
    int olen = blen * (1 + logk);
    int len = olen * (totalorder + 1);
    Complex dis = x2 - x1;

    std::vector<Complex> res(blen, Complex(0, 0, workpre));
    for (int i = 0; i < blen; i++) {
        Complex logsum;
        for (int j = 0; j < 1 + logk; j++) {
            // sum the series in bb with stride olen with Horner's method
            int last = i + j * blen + len - olen;
            Complex value = bb[last];
            for (int k = last - olen; k >= 0; k -= olen) value = value * dis + bb[k];
            // logs are in reverse order
            logsum += value * pow(mylog(dis, prescription), logk - j);
        }
        res[i] += logsum * mypow(dis, mu, prescription);
    }

    return res;
}

// sum the series of kk
std::vector<std::vector<Complex>> kksum(Complex& x1, Complex& x2, Complex& mu, int blen, int logk, int totalorder, 
    std::vector<std::vector<Complex>>& kk, int prescription) {
    if (kk.size() == 0) return {};
    
    int workpre = x1.precision();
    int olen = blen * (1 + logk);
    int len = olen * (totalorder + 1);
    int basis = kk[0].size();
    Complex dis = x2 - x1;
    std::vector<std::vector<Complex>> res(blen, std::vector<Complex>(basis, Complex(0, 0, workpre)));

    for (int i = 0; i < blen; i++) {
        std::vector<Complex> logsum(basis, Complex(0, 0, workpre));
        for (int j = 0; j < 1 + logk; j++) {
            // sum the series in kk with stride olen with Horner's method
            int last = i + j * blen + len - olen;
            std::vector<Complex> value;
            for (int k = 0; k < basis; k++) value.push_back(kk[last][k]);
            for (int l = last - olen; l >= 0; l -= olen) {
                for (int k = 0; k < basis; k++) value[k] = value[k] * dis + kk[l][k];
            }
            // logs are in reverse order
            for (int k = 0; k < basis; k++) logsum[k] += value[k] * pow(mylog(dis, prescription), logk - j);
        }
        for (int k = 0; k < basis; k++) res[i][k] += logsum[k] * mypow(dis, mu, prescription);
    }

    return res;
}

Complex mylog(const Complex& x, int prescription) {
    if (prescription == 1 || x.real() > 0 || abs(x.imag()) > compare_chop(x.precision())) return log(x);
    else {
        return log(abs(x)) + boost::math::constants::pi<Real>() * Complex(0, 1, x.precision()) * (prescription >= 0 ? 1 : -1);
    }
}

Complex mypow(const Complex& x, const Complex& y, int prescription) {
    return exp(y * mylog(x, prescription));
}

void print_behavior(std::vector<std::vector<Region>>& behs, std::ostream& os, bool mathematica) {
    if (mathematica) {
        os << "{";
        for (int i = 0; i < behs.size(); i++) {
            if (i > 0) os << ", ";
            os << "{";
            for (int j = 0; j < behs[i].size(); j++) {
                if (j > 0) os << ", ";
                os << "{" << behs[i][j].first << ", " << behs[i][j].second << "}";
            }
            os << "}";
        }
        os << "}";
    } else {
        for (int i = 0; i < behs.size(); i++) {
            os << "block[" << i << "]: ";
            for (int j = 0; j < behs[i].size(); j++) {
                os << "(" << behs[i][j].first << ", " << behs[i][j].second << ") ";
            }
            os << "\n";
        }
        os << std::endl;
    }

    return ;
}

void print_regser(RegSer& res, std::ostream& os, bool mathematica) {
    if (mathematica) {
        os << "{";
        for (int j = 0; j < res.regser.size(); j++) {
            if (j > 0) os << ", ";
            os << "{";
            for (int k = 0; k < res.regser[j].size(); k++) {
                if (k > 0) os << ", ";
                print_complex(os, res.regser[j][k]);
            }
            os << "}\n";
        }
        os << "}";
    } else {
        os << "Point: " << res.point << "\n";
        for (int j = 0; j < res.regser.size(); j++) {
            os << "j[" << j << "]: ";
            for (int k = 0; k < res.regser[j].size(); k++) {
                os << res.regser[j][k] << " ";
            }
            os << "\n";
        }
        os << std::endl;
    }
    return ;
}

void print_asyser(AsySer& res, std::ostream& os, bool mathematica) {
    if (mathematica) {
        // Output as list of list of replacement rules
        // Structure: {{rule1, rule2, ...}, {rule1, rule2, ...}, ...}
        // Each rule: Factor.first -> {{log0 coeffs}, {log1 coeffs}, ...}
        os << "{";
        for (int j = 0; j < res.asyser.size(); j++) {
            if (j > 0) os << ", ";
            os << "{";
            for (int k = 0; k < res.asyser[j].size(); k++) {
                if (k > 0) os << ", ";
                // Output the behavior (power) as the key
                os << res.behaviors[j][k].first << " -> {";
                // Output the expansion coefficients for each log power
                for (int l = 0; l < res.asyser[j][k].size(); l++) {
                    if (l > 0) os << ", ";
                    os << "{";
                    for (int m = 0; m < res.asyser[j][k][l].size(); m++) {
                        if (m > 0) os << ", ";
                        print_complex(os, res.asyser[j][k][l][m]);
                    }
                    os << "}";
                }
                os << "}";
            }
            os << "}\n";
        }
        os << "}";
    } else {
        os << "Point: " << res.point << "\n";
        os << "Behaviors: " << "\n";
        print_behavior(res.behaviors, os, false);
        for (int j = 0; j < res.asyser.size(); j++) {
            os << "j[" << j << "]: " << std::endl;
            for (int k = 0; k < res.asyser[j].size(); k++) {
                for (int l = 0; l < res.asyser[j][k].size(); l++) {
                    os << "(" << res.behaviors[j][k].first << ", " << l << ")" << '\n';
                    for (int m = 0; m < res.asyser[j][k][l].size(); m++) {
                        os << res.asyser[j][k][l][m] << " ";
                    }
                    os << '\n';
                }
                os << '\n';
            }
            os << '\n';
        }
        os << std::endl;
    }
    return ;
}


// only for singular points. from -1 to f.size(), less than -1 order are discarded
// multiply series f with inverse of poly, with exponent exp (leading zeros in poly) and offset off (subbeh - beh), for singular points
Poly inverse_poly(const Poly& f, const Poly& poly, int exp, int off) {
    int workpre = f[0].precision();
    int pad = off - exp + 1;
    // assert(off >= 0);

    Poly coe(f.size() + 1, Complex(0, 0, workpre));
    if (pad < 0) {
        // pad < 0 only in regions where powers are filtered
        // shift a negative integer to f.size() - |index|
        int len = coe.size();
        auto shift = [&len](int i) -> int { 
            if (i < 0) return len + i;
            else return i; 
        };
        for (int i = pad; i < int(f.size()) + 1 + pad; i++) {
            if (i - pad != f.size()) coe[shift(i)] = f[i - pad];

            for (int j = 1; j < poly.size() - exp; j++) {
                if (i - pad - j < 0) break;
                coe[shift(i)] -= coe[shift(i - j)] * poly[j + exp];
            }
            coe[shift(i)] /= poly[exp];
        }
        // the last pad elements can not be determined anyway, but will introduce large errors if not set to 0
        for (int i = pad; i < 0; i++) coe[shift(i)] = 0;
        // std::cout << "dropped " << pad << " elements." << std::endl;
    } else {
        for (int i = pad; i < f.size() + 1; i++) {
            if (i - pad != f.size()) coe[i] = f[i - pad];

            for (int j = 1; j < poly.size() - exp; j++) {
                if (i - pad - j < 0) break;
                coe[i] -= coe[i - j] * poly[j + exp];
            }
            coe[i] /= poly[exp];
        }
    }
    return coe;
}

std::vector<Complex> pick_zero(AsySer& res) {
    std::vector<std::vector<Mat<Complex>>>& exps = res.asyser;
    std::vector<std::vector<Region>>& behs = res.behaviors;
    std::vector<Complex> sol(exps.size(), 0);

    for (int i = 0; i < exps.size(); i++) {
        for (int j = 0; j < behs[i].size(); j++) {
            if (is_integer(behs[i][j].first)) {
                int leading = (int)(behs[i][j].first);
                if (leading <= 0 && leading + (int)exps[i][j][0].size() - 1 >= 0) {
                    // find the coefficient in front of x^0 * (log x)^0
                    sol[i] = exps[i][j][0][ - leading];
                }
                break;
            }
        }
    }
    return sol;
}

} // namespace desolver
