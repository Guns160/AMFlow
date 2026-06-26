#include "quadsolver.hpp"
#include "io.hpp"

namespace desolver {

#ifdef QUAD
void to_complex(const std::vector<Rational>& poly, std::vector<QuadC>& res) {
    res.resize(poly.size());
    for (size_t i = 0; i < poly.size(); i++) {
        res[i] = static_cast<QuadC>(Complex(poly[i]).str(36));
    }
    return ;
}

void to_complex(const std::vector<ComRat>& poly, std::vector<QuadC>& res) {
    res.resize(poly.size());
    for (size_t i = 0; i < poly.size(); i++) {
        res[i].real() = static_cast<QuadR>(Real(poly[i].real()).str(36));
        res[i].imag() = static_cast<QuadR>(Real(poly[i].imag()).str(36));
    }
    return ;
}

void QuadSolver::init() {
    // initialize dx, ax, bn, bd with correct sizes
    dx.resize(blocks.size());
    ax.resize(blocks.size());
    bn.resize(blocks.size());
    bd.resize(blocks.size());
    for (size_t i = 0; i < blocks.size(); i++) {
        int blen = blocks[i].size();
        ax[i].resize(blen, std::vector<std::vector<QuadC>>(blen, std::vector<QuadC>()));
        bn[i].resize(blen, std::vector<std::vector<QuadC>>(subids[i].size(), std::vector<QuadC>()));
        bd[i].resize(blen, std::vector<std::vector<QuadC>>(subids[i].size(), std::vector<QuadC>()));
    }
}

void QuadSolver::matrix_translation(QuadC x1) {
    // cast rational ax0, bn0, bd0, dx0 to complex ax, bn, bd, dx
std::visit([this](const auto& Elem) {
    for (size_t i = 0; i < blocks.size(); i++) {
        to_complex(Elem.dx0[i], dx[i]);
        for (size_t j = 0; j < blocks[i].size(); j++) {
            for (size_t k = 0; k < blocks[i].size(); k++) {
                to_complex(Elem.ax0[i][j][k], ax[i][j][k]);
            }
            for (size_t k = 0; k < subids[i].size(); k++) {
                to_complex(Elem.bn0[i][j][k], bn[i][j][k]);
                to_complex(Elem.bd0[i][j][k], bd[i][j][k]);
            }
        }
    }
}, storage);

    // for each block in blocks, shift dx, ax, bn, bd by x1
    for (size_t i = 0; i < blocks.size(); i++) {
        poly_shift(dx[i], x1);
        for (size_t j = 0; j < blocks[i].size(); j++) {
            for (size_t k = 0; k < blocks[i].size(); k++) {
                poly_shift(ax[i][j][k], x1);
            }
            for (size_t k = 0; k < subids[i].size(); k++) {
                poly_shift(bn[i][j][k], x1);
                poly_shift(bd[i][j][k], x1);
            }
        }
    }
    
    return ;
}

std::vector<std::vector<QuadC>> QuadSolver::map_rational_expansion(int index, std::vector<std::vector<QuadC>>& exps) {
    std::vector<std::vector<QuadC>> nh(blocks[index].size(), std::vector<QuadC>(exps[0].size(), 0));

    std::vector<std::vector<QuadC>> term(subids[index].size());
    for (size_t i = 0; i < blocks[index].size(); i++) {
        if (sub_blocks[index].size() == 0) continue;
        for (size_t j = 0; j < subids[index].size(); j++) {
            term[j] = rational_expansion(bn[index][i][j], bd[index][i][j], exps[subids[index][j]]);
        }

        for (size_t j = 0; j < term.size(); j++) {
            for (size_t n = 0; n < exps[0].size(); n++) nh[i][n] += term[j][n];
        }
    }
    return nh;
}

void QuadSolver::regular_expansion(QuadC x1, std::vector<QuadC>& bc, std::vector<std::vector<QuadC>>& exps) {
    ScopedTimer timer("regular_expansion", 2);
    matrix_translation(x1);

    exps.resize(bc.size());
    for (int i = 0; i < bc.size(); i++) {
        exps[i].resize(order + 1);
        exps[i][0] = bc[i];
        for (int j = 1; j <= order; j++) exps[i][j] = 0;
    }
    
    // ScopedTimer timer2("regular_expansion_mainloop", 0);
    // loop through the blocks
    for (int i = 0; i < blocks.size(); i++) {
        std::vector<std::vector<QuadC>> nh = map_rational_expansion(i, exps);
    
        for (int n = 1; n <= order; n++) {
            // calculate nth order coefficients by matching n-1th order in eta
            for (int j = 0; j < blocks[i].size(); j++) {
                exps[blocks[i][j]][n] = nh[j][n - 1];
                for (int dd = 1; dd < dx[i].size(); dd++) {
                    if (n - dd <= 0) break;
                    exps[blocks[i][j]][n] -= (n - dd) * dx[i][dd] * exps[blocks[i][j]][n - dd];
                }
                for (int k = 0; k < blocks[i].size(); k++) {
                    for (int aa = 0; aa < ax[i][j][k].size(); aa++) {
                        if (n - aa - 1 < 0) break;
                        exps[blocks[i][j]][n] += ax[i][j][k][aa] * exps[blocks[i][k]][n - aa - 1];
                    }
                }
                exps[blocks[i][j]][n] /= (n * dx[i][0]);
            }
        }
    }

    return;
}

void QuadSolver::regular_run(std::vector<QuadC>& run, std::vector<QuadC>& bc) {
    ScopedTimer timer("regular_run", 1);
    std::vector<std::vector<QuadC>> exps;
    for (size_t i = 0; i < run.size() - 1; i++) {
        mhandler << "Running from " << run[i] << " to " << run[i + 1] << "..." << std::endl;
        regular_expansion(run[i], bc, exps);
        // update bc
        QuadC dis = run[i + 1] - run[i];
        for (int i = 0; i < exps.size(); i++) {
            // sum each series with Horner's method
            bc[i] = exps[i].back();
            for (int j = int(exps[i].size()) - 2; j >= 0; j--) {
                bc[i] = bc[i] * dis + exps[i][j];
            }
        }
    }
}
#endif

} // namespace desolver
