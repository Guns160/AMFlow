#include "redcoeff.hpp"

namespace desolver {

void RedCoeff::init() {
    std::visit([this](const auto& Elem) {
        row = Elem.num.size();
        col = Elem.num[0].size();
    }, storage);
    
    num_coe.resize(row);
    den_coe.resize(row);
    for (size_t i = 0; i < row; i++) {
        num_coe[i].resize(col);
        den_coe[i].resize(col);
    }
}

void RedCoeff::matrix_translation(Complex x1) {
    // cast rational ax0, bn0, bd0, dx0 to complex ax, bn, bd, dx
    std::visit([this](const auto& Elem) {
        for (size_t i = 0; i < row; i++) {
            for (size_t j = 0; j < col; j++) {
                to_complex(Elem.num[i][j], num_coe[i][j], workpre);
                to_complex(Elem.den[i][j], den_coe[i][j], workpre);
            }
        }
    }, storage);

    for (size_t i = 0; i < row; i++) {
        for (size_t j = 0; j < col; j++) {
            poly_shift(num_coe[i][j], x1);
            poly_shift(den_coe[i][j], x1);
        }
    }

    return ;
}

void RedCoeff::matrix_inverse() {
std::visit([this](const auto& Elem) {
    int maxn, maxd, diff, diffn, diffd;
    for (size_t i = 0; i < row; i++) {
        for (size_t j = 0; j < col; j++) {
            maxn = int(Elem.num[i][j].size()) - 1;
            maxd = int(Elem.den[i][j].size()) - 1;
            diff = maxd - maxn;
            if (diff > 0) {
                diffn = 0;
                diffd = diff;
            } else {
                diffn = -diff;
                diffd = 0;
            }
            num_coe[i][j].resize(maxn + 1 + diffn);
            den_coe[i][j].resize(maxd + 1 + diffd);
            for (int k = 0; k < diffn; k++) num_coe[i][j][k] = Complex(0, 0, workpre);
            for (int k = 0; k < diffd; k++) den_coe[i][j][k] = Complex(0, 0, workpre);
            for (int k = 0; k < maxd + 1; k++) {
                num_coe[i][j][k + diffn] = to_complex(Elem.den[i][j][maxd - k], workpre);
            }
            for (int k = 0; k < maxn + 1; k++) {
                den_coe[i][j][k + diffd] = to_complex(Elem.num[i][j][maxn - k], workpre);
            }
        }
    }
}, storage);
    return ;
}

RegSer RedCoeff::compute_series(RegSer& input) {
    RegSer res;
    res.point = input.point;
    matrix_translation(res.point);
    
    Poly term;
    res.regser.resize(row);
    for (size_t i = 0; i < row; i++) {
        res.regser[i].resize(input.regser[0].size(), Complex(0, 0, input.point.precision()));
        for (size_t j = 0; j < col; j++) {
            term = rational_expansion(num_coe[i][j], den_coe[i][j], input.regser[j]);
            for (size_t k = 0; k < term.size(); k++) {
                res.regser[i][k] += term[k];
            }
        }
    }   
    return res;
}

AsySer RedCoeff::compute_series(AsySer& input) {
    AsySer res;
    res.point = input.point;
    matrix_translation(res.point);

    Real schop = sparse_chop(workpre);
    std::vector<std::vector<Region>>& behs = input.behaviors;
    std::vector<std::vector<Mat<Complex>>>& exps = input.asyser;

    // add exponent
    exponent.resize(row);
    for (size_t i = 0; i < row; i++) {
        exponent[i].resize(col);
        for (size_t j = 0; j < col; j++) {
            exponent[i][j] = first_nonzero(den_coe[i][j], schop);
        }
    }

    // find the union behaviors
    res.behaviors.resize(row);
    for (size_t i = 0; i < row; i++) {
        std::vector<std::vector<Region>> allbeh = behs;
        for (size_t j = 0; j < col; j++) {
            for (size_t k = 0; k < allbeh[j].size(); k++) {
                allbeh[j][k].first -= exponent[i][j];
            }
        }
        res.behaviors[i] = merge_behavior(allbeh, false);
    }

    // compute the coefficients
    Poly term;
    size_t order = exps[0][0][0].size() - 1;
    res.asyser.resize(row);
    for (size_t i = 0; i < row; i++) {
        int rlen = res.behaviors[i].size();
        res.asyser[i].resize(rlen);
        for (int j = 0; j < rlen; j++) {
            int logk = res.behaviors[i][j].second;
            res.asyser[i][j].resize(logk + 1);
            for (int p = 0; p < logk + 1; p++) {
                res.asyser[i][j][p].resize(order + 1, Complex(0, 0, res.point.precision()));
            }

            for (size_t l = 0; l < col; l++) {
                int pos = -1, diff = 0;
                for (int k = 0; k < behs[l].size(); k++) {
                    Rational differ = behs[l][k].first - res.behaviors[i][j].first;
                    if (is_integer(differ)) {
                        pos = k;
                        diff = (int)differ;
                        break;
                    }
                }

                if (pos == -1) continue;

                for (int p = 0; p < logk + 1; p++) {
                    if (exps[l][pos].size() > p) {
                        // Note: term starts from -1 power! Since we do not subtract extra 1 in behavior, we are safe.
                        term = inverse_poly(times_poly(exps[l][pos][p], num_coe[i][l]), den_coe[i][l], exponent[i][l], diff);
                        for (size_t k = 0; k < order + 1; k++) {
                            res.asyser[i][j][p][k] += term[k + 1];
                        }
                    }
                }
            }
        }
    }
    return res;
}

} // namespace desolver
