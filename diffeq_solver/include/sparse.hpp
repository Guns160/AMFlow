#ifndef SPARSE_HPP
#define SPARSE_HPP

#include <algorithm>
#include <utility>
#include <vector>

#include "utils.hpp"

namespace desolver {

// Phase-2 optimization (C1): Contiguous sorted sparse equation replacing
// std::map<int, Complex, std::greater<int>>. Keys are kept strictly descending
// (matching std::greater<int>), so key -1 (the non-homogeneous RHS) is always last.
struct Eq {
    using Entry = std::pair<int, Complex>;
    std::vector<Entry> entries;

    auto begin() noexcept { return entries.begin(); }
    auto end() noexcept { return entries.end(); }
    auto begin() const noexcept { return entries.begin(); }
    auto end() const noexcept { return entries.end(); }
    size_t size() const noexcept { return entries.size(); }
    bool empty() const noexcept { return entries.empty(); }
    void reserve(size_t n) { entries.reserve(n); }
    void clear() noexcept { entries.clear(); }

    // Append raw term before finalize_sort_merge() (used by gen_homo_eqs)
    inline void push_raw(int key, Complex&& val) {
        entries.emplace_back(key, std::move(val));
    }

    inline void push_raw(int key, const Complex& val) {
        entries.emplace_back(key, val);
    }

    // Sort strictly descending by key, merge duplicates in-place, drop |val| < chop (keep key -1).
    void finalize_sort_merge(const Real& chop, mpfr_exp_t chop_exp) {
        if (entries.empty()) return;
        std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
            return a.first > b.first;
        });
        size_t w = 0;
        for (size_t r = 0; r < entries.size(); ++r) {
            if (w > 0 && entries[w - 1].first == entries[r].first) {
                mpc_add_inplace(entries[w - 1].second, entries[r].second);
            } else {
                if (w != r) entries[w] = std::move(entries[r]);
                ++w;
            }
        }
        entries.resize(w);
        // Prune near-zero terms (never drop RHS key -1)
        size_t keep = 0;
        for (size_t r = 0; r < entries.size(); ++r) {
            if (entries[r].first == -1 || !fast_lt_chop(entries[r].second, chop, chop_exp)) {
                if (keep != r) entries[keep] = std::move(entries[r]);
                ++keep;
            }
        }
        entries.resize(keep);
    }

    // Set RHS entry (key == -1), which is always the smallest key -> back of vector.
    void set_rhs(const Complex& val) {
        if (!entries.empty() && entries.back().first == -1) {
            entries.back().second = val;
        } else {
            entries.emplace_back(-1, val);
        }
    }

    // Binary search for a key in descending-sorted entries.
    Complex* find_ptr(int key) noexcept {
        auto it = std::lower_bound(
            entries.begin(), entries.end(), key,
            [](const Entry& e, int k) { return e.first > k; }
        );
        if (it != entries.end() && it->first == key) return &it->second;
        return nullptr;
    }

    const Complex* find_ptr(int key) const noexcept {
        auto it = std::lower_bound(
            entries.begin(), entries.end(), key,
            [](const Entry& e, int k) { return e.first > k; }
        );
        if (it != entries.end() && it->first == key) return &it->second;
        return nullptr;
    }
};

// reorder the linear system such that leading rows are sufficient to solve it
void ensure_full_rank(Mat<Complex>& matrix);
// performs row reduction on a matrix of Complex to RREF
void row_reduce(Mat<Complex>& matrix);
// solve a linear system from matrix in RREF form
// solution is stored in sol parameter
// return error code: 0 = no error, 1 = inconsistent system, 2 = infinite solutions
int solve_matrix(const Mat<Complex>& matrix, std::vector<Complex>& sol, const Real& tolerance);

// perform sparse gaussian elimination on a system of equations eqs, where non-homogeneous terms nh are added as the last variable
// return the relation and the residue (reduced system) as index of the equations
void sparse_gaussian(std::vector<Eq>& eqs, std::vector<Complex>& nh, int blen, int len, std::vector<int>& relation,
    std::vector<int>& system, Real& chop);

} // namespace desolver

#endif // SPARSE_HPP