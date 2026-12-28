#include "series.hpp"
#include "io.hpp"

namespace desolver {

void RegSer::sum(const Complex& x2, std::vector<Complex>& res) {
    int workpre = point.precision();
    res.resize(regser.size(), Complex(0, 0, workpre));
    Complex dis = x2 - point;
    auto& sc = thread_mpc_scratch(mpc_prec_bits(point));
    const auto* dis_ptr = dis.backend().data();

    for (size_t i = 0; i < regser.size(); i++) {
        // sum each series with Horner's method using raw in-place MPC (real/imag fast path)
        res[i] = regser[i].back();
        auto* rptr = res[i].backend().data();
        for (int j = static_cast<int>(regser[i].size()) - 2; j >= 0; j--) {
            mpc_mul_fast_noalias(sc.t1, rptr, dis_ptr);
            mpc_add_fast(rptr, sc.t1, regser[i][j].backend().data());
        }
    }
}

void RegSer::integrate(const Complex& x2, std::vector<Complex>& res) {
    int workpre = point.precision();
    Real chop = compare_chop(workpre);
    res.resize(regser.size());
    for (size_t i = 0; i < regser.size(); i++) res[i] = Complex(0, 0, workpre);

    Complex dis = x2 - point;
    if (is_zero(dis, chop)) return;
    auto& sc = thread_mpc_scratch(mpc_prec_bits(point));
    const auto* dis_ptr = dis.backend().data();

    for (size_t i = 0; i < regser.size(); i++) {
        res[i] = regser[i].back();
        mpc_div_ui_inplace(res[i], static_cast<unsigned long>(regser[i].size()));
        auto* rptr = res[i].backend().data();
        for (int j = static_cast<int>(regser[i].size()) - 2; j >= 0; j--) {
            mpc_mul_fast_noalias(sc.t1, rptr, dis_ptr);
            mpc_div_ui(sc.t2, regser[i][j].backend().data(), static_cast<unsigned long>(j + 1), MPC_RNDNN);
            mpc_add_fast(rptr, sc.t1, sc.t2);
        }
        mpc_mul_inplace(res[i], dis);
    }
}

void RegSer::rescale(std::vector<int>& block, const std::vector<Complex>& lambda_powers) {
    for (size_t i = 0; i < block.size(); i++) {
        int index = block[i];
        for (size_t j = 0; j < regser[index].size(); j++) {
            regser[index][j] /= lambda_powers[j];
        }
    }
}

void AsySer::sum(const Complex& x2, std::vector<Complex>& res, int prescription) {
    int workpre = point.precision();
    res.resize(asyser.size());
    for (size_t i = 0; i < asyser.size(); i++) res[i] = Complex(0, 0, workpre);
    Complex dis = x2 - point;
    auto& sc = thread_mpc_scratch(mpc_prec_bits(point));
    const auto* dis_ptr = dis.backend().data();

    // Phase-2 C5: Hoist mylog(dis, prescription) and precompute log powers ONCE!
    size_t max_log = 0;
    for (size_t i = 0; i < asyser.size(); i++) {
        for (size_t j = 0; j < asyser[i].size(); j++) {
            if (asyser[i][j].size() > max_log) max_log = asyser[i][j].size();
        }
    }
    Complex log_dis = mylog(dis, prescription);
    std::vector<Complex> log_pows(std::max<size_t>(1, max_log), Complex(1, 0, workpre));
    for (size_t k = 1; k < log_pows.size(); ++k) {
        log_pows[k] = log_pows[k - 1];
        mpc_mul_inplace(log_pows[k], log_dis);
    }

    // Cache dis^mu across integrals sharing the same behavior exponent
    std::vector<std::pair<Rational, Complex>> pow_cache;
    auto get_dis_pow = [&](const Rational& mu) -> const Complex& {
        for (const auto& kv : pow_cache) {
            if (kv.first == mu) return kv.second;
        }
        Complex val = exp(Complex(mu, 0, workpre) * log_dis);
        pow_cache.emplace_back(mu, std::move(val));
        return pow_cache.back().second;
    };

    Complex value(0, 0, workpre);
    Complex log_term(0, 0, workpre);
    for (size_t i = 0; i < asyser.size(); i++) {
        for (size_t j = 0; j < asyser[i].size(); j++) {
            mpc_set_zero_exact(log_term);
            for (size_t k = 0; k < asyser[i][j].size(); k++) {
                value = asyser[i][j][k].back();
                auto* vptr = value.backend().data();
                for (int l = static_cast<int>(asyser[i][j][k].size()) - 2; l >= 0; l--) {
                    mpc_mul_fast_noalias(sc.t1, vptr, dis_ptr);
                    mpc_add_fast(vptr, sc.t1, asyser[i][j][k][l].backend().data());
                }
                if (k == 0) {
                    mpc_add_inplace(log_term, value);
                } else {
                    mpc_mul_add_inplace(log_term, value, log_pows[k], sc.t1);
                }
            }
            const Complex& dis_mu = get_dis_pow(behaviors[i][j].first);
            mpc_mul_add_inplace(res[i], log_term, dis_mu, sc.t1);
        }
    }
}

// only checks for eta^(-1) coefficients
int AsySer::integrate(const Complex& x2, std::vector<Complex>& res, int prescription) {
    int workpre = point.precision();
    Real chop = compare_chop(workpre);
    int n_mi = static_cast<int>(asyser.size());
    res.resize(asyser.size());
    for (size_t i = 0; i < asyser.size(); i++) res[i] = Complex(0, 0, workpre);
    Complex dis = x2 - point;
    if (is_zero(dis, chop)) return 0;

    int order = static_cast<int>(asyser[0][0][0].size());
    Real tolerance = sparse_chop(static_cast<int>(order / 3.33 * 0.8));
    auto& sc = thread_mpc_scratch(mpc_prec_bits(point));

    // Hoist mylog(dis, prescription) ONCE
    Complex log_dis = mylog(dis, prescription);
    std::vector<Complex> log_pows = {Complex(1, 0, workpre)};
    auto get_log_pow = [&](size_t k) -> const Complex& {
        while (log_pows.size() <= k) {
            Complex nxt = log_pows.back();
            mpc_mul_inplace(nxt, log_dis);
            log_pows.push_back(std::move(nxt));
        }
        return log_pows[k];
    };

    std::vector<int> extras;
    std::vector<Rational> mins;
    for (int i = 0; i < n_mi; i++) {
        for (size_t j = 0; j < asyser[i].size(); j++) {
            bool found = false;
            for (size_t k = 0; k < mins.size(); k++) {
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
    std::vector<Complex> dis_min_pows(mins.size());
    std::vector<Complex> powers(order);
    powers[0] = dis;
    for (int i = 1; i < order; i++) powers[i] = powers[i - 1] * dis;
    for (size_t i = 0; i < mins.size(); i++) {
        dis_min_pows[i] = exp(Complex(mins[i], 0, workpre) * log_dis);
        int_map[i] = std::vector<std::vector<Complex>>();
        int_map[i].push_back(powers);
        for (int j = 0; j < extras[i]; j++) int_map[i][0].push_back(int_map[i][0].back() * dis);
        for (size_t j = 0; j < int_map[i][0].size(); j++) {
            if (static_cast<int>(j) + 1 + mins[i] == 0) int_map[i][0][j] = Complex(0, 0, workpre);
            else int_map[i][0][j] /= (static_cast<int>(j) + 1 + mins[i]);
        }
    }

    for (size_t i = 0; i < asyser.size(); i++) {
        for (size_t j = 0; j < asyser[i].size(); j++) {
            Complex region_value(0, 0, workpre);
            int index = 0;
            int diff = 0;
            for (size_t k = 0; k < mins.size(); k++) {
                Rational differ = behaviors[i][j].first - mins[k];
                if (is_integer(differ)) {
                    index = static_cast<int>(k);
                    diff = (int)differ;
                    break;
                }
            }

            std::vector<std::vector<Complex>>& int_nk = int_map[index];
            for (size_t k = 0; k < asyser[i][j].size(); k++) {
                if (k >= int_nk.size()) {
                    std::vector<Complex> new_int(int_nk[0].size());
                    const Complex& lpk = get_log_pow(k);
                    for (size_t n = 0; n < int_nk[0].size(); n++) {
                        if (static_cast<int>(n) + 1 + mins[index] == 0) new_int[n] = Complex(0, 0, workpre);
                        else new_int[n] = int_nk[0][n] * lpk - int_nk[k - 1][n] * static_cast<int>(k) / (static_cast<int>(n) + 1 + mins[index]);
                    }
                    int_nk.push_back(std::move(new_int));
                }

                for (int n = 0; n < order; n++) {
                    if (n + behaviors[i][j].first + 1 == 0) {
                        if (is_zero(asyser[i][j][k][n], tolerance)) continue;
                        else {
                            mhandler << "Warning: Divergent term eta^(-1) with coefficient "
                                << asyser[i][j][k][n] << "encountered. " << std::endl;
                            return -1;
                        }
                    }
                    mpc_mul_add_inplace(region_value, asyser[i][j][k][n], int_nk[k][n + diff], sc.t1);
                }
            }
            mpc_mul_add_inplace(res[i], region_value, dis_min_pows[index], sc.t1);
        }
    }

    return 0;
}

void AsySer::rescale(std::vector<int>& block, const std::vector<Complex>& lambda_powers) {
    for (size_t i = 0; i < block.size(); i++) {
        int index = block[i];
        for (size_t j = 0; j < asyser[index].size(); j++) {
            Complex a = pow(lambda_powers[1], behaviors[index][j].first);
            Complex b = log(lambda_powers[1]);
            for (size_t n = 0; n < asyser[index][j][0].size(); n++) {
                int last = static_cast<int>(asyser[index][j].size()) - 1;
                for (int k = 0; k < last; k++) {
                    for (int l = last - 1; l >= k; l--) {
                        asyser[index][j][l][n] = asyser[index][j][l][n] - asyser[index][j][l + 1][n] * b;
                    }
                }
                for (int k = 0; k < last + 1; k++) {
                    asyser[index][j][k][n] /= a * lambda_powers[n];
                }
            }
        }
    }
}

void rescale_nh(std::vector<Complex>& nh, Region block_beh, int blen, const std::vector<Complex>& lambda_powers) {
    Complex a = pow(lambda_powers[1], block_beh.first);
    Complex b = log(lambda_powers[1]);
    int logk = block_beh.second;
    int olen = blen * (1 + logk);
    for (int m = 0; m < blen; m++) {
        for (size_t n = 0; n < nh.size() / olen; n++) {
            int offset = static_cast<int>(n) * olen;
            for (int k = 0; k < logk; k++) {
                for (int l = logk - 1; l >= k; l--) {
                    int first = m + (logk - l) * blen;
                    nh[offset + first] = nh[offset + first] + nh[offset + first - blen] * b;
                }
            }
            for (int k = 0; k < logk + 1; k++) {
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
// Phase-2 C5: Hoist log_dis, log_pows[], and dis_mu ONCE outside all loops + raw MPC Horner!
std::vector<Complex> bbsum(Complex& x1, Complex& x2, Complex& mu, int blen, int logk, int totalorder,
    std::vector<Complex>& bb, int prescription) {
    int workpre = x1.precision();
    int olen = blen * (1 + logk);
    int len = olen * (totalorder + 1);
    Complex dis = x2 - x1;
    auto& sc = thread_mpc_scratch(mpc_prec_bits(x1));
    const auto* dis_ptr = dis.backend().data();

    Complex log_dis = mylog(dis, prescription);
    std::vector<Complex> log_pows(logk + 1, Complex(1, 0, workpre));
    for (int p = 1; p <= logk; ++p) {
        log_pows[p] = log_pows[p - 1];
        mpc_mul_inplace(log_pows[p], log_dis);
    }
    Complex dis_mu = exp(mu * log_dis);

    std::vector<Complex> res(blen, Complex(0, 0, workpre));
    Complex value(0, 0, workpre);
    Complex logsum(0, 0, workpre);

    for (int i = 0; i < blen; i++) {
        mpc_set_zero_exact(logsum);
        for (int j = 0; j < 1 + logk; j++) {
            int last = i + j * blen + len - olen;
            value = bb[last];
            auto* vptr = value.backend().data();
            for (int k = last - olen; k >= 0; k -= olen) {
                mpc_mul_fast_noalias(sc.t1, vptr, dis_ptr);
                mpc_add_fast(vptr, sc.t1, bb[k].backend().data());
            }
            const int lp = logk - j;
            if (lp == 0) {
                mpc_add_inplace(logsum, value);
            } else {
                mpc_mul_add_inplace(logsum, value, log_pows[lp], sc.t1);
            }
        }
        mpc_mul_add_inplace(res[i], logsum, dis_mu, sc.t1);
    }

    return res;
}

// sum the series of kk
// Phase-2 C5: Hoist log_dis, log_pows[], and dis_mu ONCE outside triple loop + raw MPC Horner!
std::vector<std::vector<Complex>> kksum(Complex& x1, Complex& x2, Complex& mu, int blen, int logk, int totalorder,
    std::vector<std::vector<Complex>>& kk, int prescription) {
    if (kk.empty()) return {};

    int workpre = x1.precision();
    int olen = blen * (1 + logk);
    int len = olen * (totalorder + 1);
    int basis = static_cast<int>(kk[0].size());
    Complex dis = x2 - x1;
    auto& sc = thread_mpc_scratch(mpc_prec_bits(x1));
    const auto* dis_ptr = dis.backend().data();

    Complex log_dis = mylog(dis, prescription);
    std::vector<Complex> log_pows(logk + 1, Complex(1, 0, workpre));
    for (int p = 1; p <= logk; ++p) {
        log_pows[p] = log_pows[p - 1];
        mpc_mul_inplace(log_pows[p], log_dis);
    }
    Complex dis_mu = exp(mu * log_dis);

    std::vector<std::vector<Complex>> res(blen, std::vector<Complex>(basis, Complex(0, 0, workpre)));
    std::vector<Complex> logsum(basis, Complex(0, 0, workpre));
    std::vector<Complex> value(basis, Complex(0, 0, workpre));

    for (int i = 0; i < blen; i++) {
        for (int k = 0; k < basis; ++k) mpc_set_zero_exact(logsum[k]);
        for (int j = 0; j < 1 + logk; j++) {
            int last = i + j * blen + len - olen;
            for (int k = 0; k < basis; k++) value[k] = kk[last][k];
            for (int l = last - olen; l >= 0; l -= olen) {
                const auto& kkl = kk[l];
                for (int k = 0; k < basis; k++) {
                    auto* vptr = value[k].backend().data();
                    mpc_mul_fast_noalias(sc.t1, vptr, dis_ptr);
                    mpc_add_fast(vptr, sc.t1, kkl[k].backend().data());
                }
            }
            const int lp = logk - j;
            if (lp == 0) {
                for (int k = 0; k < basis; k++) mpc_add_inplace(logsum[k], value[k]);
            } else {
                const Complex& lpow = log_pows[lp];
                for (int k = 0; k < basis; k++) mpc_mul_add_inplace(logsum[k], value[k], lpow, sc.t1);
            }
        }
        for (int k = 0; k < basis; k++) {
            mpc_mul_add_inplace(res[i][k], logsum[k], dis_mu, sc.t1);
        }
    }

    return res;
}

Complex mylog(const Complex& x, int prescription) {
    if (prescription == 1 || x.real() > 0 || abs(x.imag()) > compare_chop(x.precision())) return log(x);
    return log(abs(x)) + boost::math::constants::pi<Real>() * Complex(0, 1, x.precision()) * (prescription >= 0 ? 1 : -1);
}

Complex mypow(const Complex& x, const Complex& y, int prescription) {
    return exp(y * mylog(x, prescription));
}

void print_behavior(std::vector<std::vector<Region>>& behs, std::ostream& os, bool mathematica) {
    if (mathematica) {
        os << "{";
        for (size_t i = 0; i < behs.size(); i++) {
            if (i > 0) os << ", ";
            os << "{";
            for (size_t j = 0; j < behs[i].size(); j++) {
                if (j > 0) os << ", ";
                os << "{" << behs[i][j].first << ", " << behs[i][j].second << "}";
            }
            os << "}";
        }
        os << "}";
    } else {
        for (size_t i = 0; i < behs.size(); i++) {
            os << "block[" << i << "]: ";
            for (size_t j = 0; j < behs[i].size(); j++) {
                os << "(" << behs[i][j].first << ", " << behs[i][j].second << ") ";
            }
            os << "\n";
        }
        os << std::endl;
    }
}

void print_regser(RegSer& res, std::ostream& os, bool mathematica) {
    if (mathematica) {
        os << "{";
        for (size_t j = 0; j < res.regser.size(); j++) {
            if (j > 0) os << ", ";
            os << "{";
            for (size_t k = 0; k < res.regser[j].size(); k++) {
                if (k > 0) os << ", ";
                print_complex(os, res.regser[j][k]);
            }
            os << "}\n";
        }
        os << "}";
    } else {
        os << "Point: " << res.point << "\n";
        for (size_t j = 0; j < res.regser.size(); j++) {
            os << "j[" << j << "]: ";
            for (size_t k = 0; k < res.regser[j].size(); k++) {
                os << res.regser[j][k] << " ";
            }
            os << "\n";
        }
        os << std::endl;
    }
}

void print_asyser(AsySer& res, std::ostream& os, bool mathematica) {
    if (mathematica) {
        os << "{";
        for (size_t j = 0; j < res.asyser.size(); j++) {
            if (j > 0) os << ", ";
            os << "{";
            for (size_t k = 0; k < res.asyser[j].size(); k++) {
                if (k > 0) os << ", ";
                os << res.behaviors[j][k].first << " -> {";
                for (size_t l = 0; l < res.asyser[j][k].size(); l++) {
                    if (l > 0) os << ", ";
                    os << "{";
                    for (size_t m = 0; m < res.asyser[j][k][l].size(); m++) {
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
        for (size_t j = 0; j < res.asyser.size(); j++) {
            os << "j[" << j << "]: " << std::endl;
            for (size_t k = 0; k < res.asyser[j].size(); k++) {
                for (size_t l = 0; l < res.asyser[j][k].size(); l++) {
                    os << "(" << res.behaviors[j][k].first << ", " << l << ")" << '\n';
                    for (size_t m = 0; m < res.asyser[j][k][l].size(); m++) {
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
}


// only for singular points. from -1 to f.size(), less than -1 order are discarded
// Phase-2 C2: precompute inv_pexp = 1/poly[exp] ONCE + bit-exact real/imag fast-path MAC!
Poly inverse_poly(const Poly& f, const Poly& poly, int exp, int off) {
    if (f.empty()) return {};
    int workpre = f[0].precision();
    int pad = off - exp + 1;

    const int flen = static_cast<int>(f.size());
    const int ptail = static_cast<int>(poly.size()) - exp;
    Poly coe(flen + 1, Complex(0, 0, workpre));

    auto& sc = thread_mpc_scratch(mpc_prec_bits(f[0]));
    Complex inv_pexp(0, 0, workpre);
    mpc_inv_into(inv_pexp, poly[exp]);

    // Precollect nonzero tail offsets j >= 1
    std::vector<int> nz_j;
    nz_j.reserve(std::max(0, ptail));
    for (int j = 1; j < ptail; ++j) {
        if (!mpc_is_exact_zero(poly[j + exp])) nz_j.push_back(j);
    }

    if (pad < 0) {
        int len = static_cast<int>(coe.size());
        auto shift = [len](int i) noexcept -> int {
            return (i < 0) ? (len + i) : i;
        };
        for (int i = pad; i < flen + 1 + pad; i++) {
            const int si = shift(i);
            if (i - pad != flen) coe[si] = f[i - pad];
            const int max_j = i - pad;
            for (int j : nz_j) {
                if (j > max_j) break;
                const Complex& cj = coe[shift(i - j)];
                if (mpc_is_exact_zero(cj)) continue;
                mpc_mul_fast_noalias(sc.t1, cj.backend().data(), poly[j + exp].backend().data());
                mpc_sub_fast(coe[si].backend().data(), coe[si].backend().data(), sc.t1);
            }
            if (!mpc_is_exact_zero(coe[si])) mpc_mul_inplace(coe[si], inv_pexp);
        }
        for (int i = pad; i < 0; i++) mpc_set_zero_exact(coe[shift(i)]);
    } else {
        for (int i = pad; i < flen + 1; i++) {
            if (i - pad != flen) coe[i] = f[i - pad];
            const int max_j = i - pad;
            for (int j : nz_j) {
                if (j > max_j) break;
                const Complex& cj = coe[i - j];
                if (mpc_is_exact_zero(cj)) continue;
                mpc_mul_fast_noalias(sc.t1, cj.backend().data(), poly[j + exp].backend().data());
                mpc_sub_fast(coe[i].backend().data(), coe[i].backend().data(), sc.t1);
            }
            if (!mpc_is_exact_zero(coe[i])) mpc_mul_inplace(coe[i], inv_pexp);
        }
    }
    return coe;
}

std::vector<Complex> pick_zero(AsySer& res) {
    std::vector<std::vector<Mat<Complex>>>& exps = res.asyser;
    std::vector<std::vector<Region>>& behs = res.behaviors;
    std::vector<Complex> sol(exps.size(), 0);

    for (size_t i = 0; i < exps.size(); i++) {
        for (size_t j = 0; j < behs[i].size(); j++) {
            if (is_integer(behs[i][j].first)) {
                int leading = (int)(behs[i][j].first);
                if (leading <= 0 && leading + static_cast<int>(exps[i][j][0].size()) - 1 >= 0) {
                    sol[i] = exps[i][j][0][-leading];
                }
                break;
            }
        }
    }
    return sol;
}

} // namespace desolver
