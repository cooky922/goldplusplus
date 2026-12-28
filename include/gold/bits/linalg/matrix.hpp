// <gold/bits/linalg/matrix.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_LINALG_MATRIX_HPP
#define __GOLD_BITS_LINALG_MATRIX_HPP

#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <mdspan>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include <bits/stl_algobase.h>
#include <bits/simd_loadstore.h>
#include <bits/simd_mask_reductions.h>
#include <gold/basic_types>
#include <gold/bits/functional/invoke.hpp>
#include <gold/bits/linalg/vector.hpp>

namespace gold::math::linalg::__linalg {

    // s_reduce_
    // - Eliminate using partial pivoting
    // - input(s): work matrix, reduction flag and relative tolerance
    // - output(s): pivot count, stopping at the first missing pivot for invertibility
    // - constraints: real work matrix
    // - pre: finite entries and 0 <= tol < 1
    // - post: work matrix overwritten
    // - time complexity: O(mn min(m, n))
    // - space complexity: O(1)
    template <bool StopOnMissingPivot = false, typename M>
    constexpr std::size_t s_reduce_(M& a, bool reduced, long double tol) {
        const auto m = a.row_size(), n = a.column_size();
        long double scale = 0;
        for (std::size_t i = 0; i < m; ++i)
            for (std::size_t j = 0; j < n; ++j)
                if (!std::isfinite(a[i, j]))
                    std::__throw_domain_error("linalg: expected finite entries");
                else
                    scale = std::max(scale, std::abs(static_cast<long double>(a[i, j])));
        const auto cutoff = tol * scale;
        std::size_t r = 0;
        for (std::size_t j = 0; j < n && r < m; ++j) {
            auto p = r;
            for (auto i = r + 1; i < m; ++i)
                if (std::abs(a[i, j]) > std::abs(a[p, j])) p = i;
            if (std::abs(a[p, j]) <= cutoff) {
                if constexpr (StopOnMissingPivot) return r;
                for (auto i = r; i < m; ++i) a[i, j] = 0;
                continue;
            }
            if (p != r)
                for (auto k = j; k < n; ++k) std::swap(a[p, k], a[r, k]);
            const auto pivot = a[r, j];
            if (reduced) {
                for (auto k = j + 1; k < n; ++k) a[r, k] /= pivot;
                a[r, j] = 1;
            }
            for (auto i = reduced ? 0uz : r + 1; i < m; ++i) {
                if (i == r) continue;
                const auto f = a[i, j] / a[r, j];
                a[i, j] = 0;
                for (auto k = j + 1; k < n; ++k)
                    a[i, k] -= f * a[r, k];
            }
            ++r;
        }
        return r;
    }

    // s_minor_
    // - Evaluate one fraction-free elimination update
    // - input(s): a, b, c, d and divisor
    // - output(s): (a * d - b * c) / divisor in T
    // - constraints: signed integer T
    // - pre: nonzero exact divisor
    // - post: checked overflow throws overflow_error
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <typename T>
    constexpr T s_minor_(T a, T b, T c, T d, T divisor) requires std::integral<T> {
        // Two signed w-bit products differ by less than 2^(2w - 1).
        // A 64-bit division is enough for elements through 32 bits.
        using W = std::conditional_t<(sizeof(T) <= 4), long long, gold::int128_t>;
        W numerator {};
        if constexpr (sizeof(T) < sizeof(W))
            numerator = W(a) * d - W(b) * c;
        else {
            W left {}, right {};
            if (__builtin_mul_overflow(a, d, &left) ||
                __builtin_mul_overflow(b, c, &right) ||
                __builtin_sub_overflow(left, right, &numerator) ||
                (divisor == -1 && numerator == std::numeric_limits<W>::lowest()))
                std::__throw_overflow_error("linalg: determinant intermediate overflow");
        }
        W value = divisor == 1 ? numerator : numerator / divisor;
        if (value < std::numeric_limits<T>::lowest() || value > std::numeric_limits<T>::max())
            std::__throw_overflow_error("linalg: Bareiss overflow");
        return T(value);
    }

    // s_det_eliminate_
    // - Eliminate a square work matrix and track row permutation parity
    // - input(s): writable row-major buffer a and order n
    // - output(s): determinant in T
    // - constraints: signed arithmetic elements
    // - pre: n >= 3 and a contains n * n finite entries
    // - post: buffer contents unspecified, overflow in checked minors throws
    // - time complexity: O(n^3)
    // - space complexity: O(1)
    template <typename T>
    constexpr T s_det_eliminate_(T* a, std::size_t n) {
        T sign = 1, prev = 1;
        for (std::size_t k = 0; k + 1 < n; ++k) {
            auto* pivot = a + k * n;
            auto* best = pivot;
            if constexpr (std::integral<T>) {
                // Bareiss needs only a nonzero pivot for exact division.
                while (!best[k]) {
                    best += n;
                    if (best == a + n * n) return 0;
                }
            } else {
                T magnitude = std::abs(pivot[k]);
                for (auto i = k + 1; i < n; ++i) {
                    const T candidate = std::abs(a[i * n + k]);
                    if (candidate > magnitude) {
                        magnitude = candidate;
                        best = a + i * n;
                    }
                }
                if (!magnitude) return 0;
            }
            if (best != pivot) {
                for (auto j = k; j < n; ++j) std::swap(best[j], pivot[j]);
                sign = -sign;
            }
            for (auto i = k + 1; i < n; ++i) {
                T* __restrict__ row = a + i * n;
                if constexpr (std::integral<T>) {
                    if (!row[k] && pivot[k] == prev) continue;
                    for (auto j = k + 1; j < n; ++j)
                        row[j] = s_minor_(pivot[k], pivot[j], row[k], row[j], prev);
                } else {
                    const T factor = row[k] / pivot[k];
                    for (auto j = k + 1; j < n; ++j)
                        row[j] -= factor * pivot[j];
                }
            }
            if constexpr (std::integral<T>) prev = pivot[k];
            else sign *= pivot[k];
        }
        if constexpr (std::integral<T>)
            if (sign < 0 && a[n * n - 1] == std::numeric_limits<T>::lowest())
                std::__throw_overflow_error("linalg: determinant overflow");
        return sign * a[n * n - 1];
    }

    template <bool Reduced, matrix_view A, typename O>
    constexpr void row_echelon_into(A input, long double tol, O out) {
        check_tolerance(tol);
        copy_into(out, input);
        elimination_view work { out };
        s_reduce_(work, Reduced, tol);
    }

    template <typename M, typename X>
    constexpr void solve_into(M& a, X& x) {
        const auto n = a.row_size();
        for (std::size_t k = 0; k < n; ++k) {
            auto p = k;
            for (auto i = k + 1; i < n; ++i)
                if (std::abs(a[i, k]) > std::abs(a[p, k])) p = i;
            if (!a[p, k]) std::__throw_domain_error("linalg: singular matrix");
            if (p != k) {
                for (auto j = k; j < n; ++j) std::swap(a[k, j], a[p, j]);
                for (std::size_t j = 0; j < x.column_size(); ++j) std::swap(x[k, j], x[p, j]);
            }
            const auto pivot = a[k, k];
            for (auto j = k; j < n; ++j) a[k, j] /= pivot;
            for (std::size_t j = 0; j < x.column_size(); ++j) x[k, j] /= pivot;
            for (std::size_t i = 0; i < n; ++i) {
                if (i == k) continue;
                const auto f = a[i, k];
                for (auto j = k; j < n; ++j) a[i, j] -= f * a[k, j];
                for (std::size_t j = 0; j < x.column_size(); ++j) x[i, j] -= f * x[k, j];
            }
        }
    }

    template <typename A, typename B>
    concept solvable = square_view<A> && (matrix_view<B> || vector_view<B>)
        && compatible<A::static_extent(0), B::static_extent(0)>
        && compatible<A::static_extent(1), B::static_extent(0)>;

    template <square_view A, typename B, typename O>
    constexpr void solve_result_into(A input, B rhs, O out) {
        using F = typename O::value_type;
        auto a = copy_matrix<F>(input);
        elimination_view work { out };
        copy_into(out, rhs);
        solve_into(a, work);
    }

    template <square_view A, typename O>
    constexpr void inversed_into(A input, O out) {
        using F = typename O::value_type;
        auto a = copy_matrix<F>(input);
        elimination_view work { out };
        for (std::size_t i = 0; i < a.row_size(); ++i)
            for (std::size_t j = 0; j < a.column_size(); ++j)
                out[i, j] = F(i == j);
        solve_into(a, work);
    }

    // Mixed static and dynamic view extents produce dynamic owning storage.
    template <typename T, std::size_t R, std::size_t C>
    constexpr auto make_matrix(std::size_t r, std::size_t c) {
        if constexpr (R == std::dynamic_extent || C == std::dynamic_extent)
            return basic_mat<T>(inplace_dynamic_fill, r, c);
        else
            return basic_mat<T, R, C> {};
    }

} // namespace gold::math::linalg::__linalg

namespace gold::math::linalg {

    // trace
    // - Sum the main diagonal
    // - input(s): matrix
    // - output(s): element type
    // - constraints: square shape
    // - pre: nonempty readable views, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <__linalg::square_view A>
    constexpr auto trace(A a) {
        const std::size_t n = a.extent(0);
        __linalg::check_equal(n, a.extent(1));
        return __linalg::trace_impl(a, n);
    }

    // transposed
    // - Copy in transposed order
    // - input(s): m x n matrix
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: rank two
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(mn)
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::matrix_view A, typename O>
        requires __linalg::matrix_out<O, typename A::value_type, A::static_extent(1), A::static_extent(0)>
    constexpr void transposed(A a, O out) {
        __linalg::check_output(out, a.extent(1), a.extent(0));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::transposed_into(a, dst);
        }, a);
    }

    // multiply
    // - Apply a matrix to a column vector
    // - input(s): m x n matrix and length-n vector
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: matching inner dimensions
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(mn)
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::matrix_view A, __linalg::vector_view V, typename O>
        requires __linalg::compatible<A::static_extent(1), V::static_extent(0)> &&
                 __linalg::vector_out<O, __linalg::common_t<A, V>, A::static_extent(0)>
    constexpr void multiply(A a, V v, O out) {
        __linalg::check_equal(a.extent(1), v.extent(0));
        __linalg::check_output(out, a.extent(0));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::multiply_into(a, v, dst);
        }, a, v);
    }

    // multiply
    // - Use the blocked kernel for standard row-major storage
    // - input(s): m x k and k x n matrices
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: matching inner dimensions
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(mkn)
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::matrix_view A, __linalg::matrix_view B, typename O>
        requires __linalg::compatible<A::static_extent(1), B::static_extent(0)> &&
                 __linalg::matrix_out<O, __linalg::common_t<A, B>, A::static_extent(0), B::static_extent(1)>
    constexpr void multiply(A a, B b, O out) {
        __linalg::check_equal(a.extent(1), b.extent(0));
        __linalg::check_output(out, a.extent(0), b.extent(1));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::multiply_into(a, b, dst);
        }, a, b);
    }

    // add
    // - Add corresponding entries
    // - input(s): two matrices
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: matching shapes
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(mn)
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::matrix_view A, __linalg::matrix_view B, typename O>
        requires (__linalg::compatible<A::static_extent(0), B::static_extent(0)> &&
                  __linalg::compatible<A::static_extent(1), B::static_extent(1)>) &&
                 __linalg::output_for<O, __linalg::common_t<A, B>, A> &&
                 __linalg::output_for<O, __linalg::common_t<A, B>, B>
    constexpr void add(A a, B b, O out) {
        __linalg::check_equal(a.extent(0), b.extent(0));
        __linalg::check_equal(a.extent(1), b.extent(1));
        __linalg::check_output(out, a.extent(0), a.extent(1));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::add_into(a, b, dst);
        }, a, b);
    }

    // scale
    // - Scale each entry
    // - input(s): matrix and signed scalar
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: rank two
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(mn)
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::matrix_view A, __linalg::numeric_element U, typename O>
        requires __linalg::output_for<O, std::common_type_t<typename A::value_type, U>, A>
    constexpr void scale(A a, U scalar, O out) {
        __linalg::check_output(out, a.extent(0), a.extent(1));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::scale_into(a, scalar, dst);
        }, a);
    }

    // transposed_view
    // - Swap extents and strides without copying
    // - input(s): m x n matrix
    // - output(s): borrowed n x m mdspan
    // - constraints: layout_left, layout_right or layout_stride
    // - pre: nonempty readable views, representable arithmetic
    // - post: result aliases the source and preserves its accessor
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <__linalg::matrix_view A>
        requires (std::same_as<typename A::layout_type, std::layout_right> ||
                  std::same_as<typename A::layout_type, std::layout_left> ||
                  std::same_as<typename A::layout_type, std::layout_stride>)
    constexpr auto transposed_view(A a) {
        using I = typename A::index_type;
        using E = std::extents<I, A::static_extent(1), A::static_extent(0)>;
        using V = std::mdspan<typename A::element_type, E, std::layout_stride, typename A::accessor_type>;
        __linalg::checked_size(a.extent(0), a.extent(1));
        E shape(a.extent(1), a.extent(0));
        typename V::mapping_type mapping(shape, std::array<I, 2> { a.stride(1), a.stride(0) });
        return V(a.data_handle(), mapping, a.accessor());
    }

    // is_invertible
    // - Test numerical full rank using the same relative cutoff as rank()
    // - input(s): matrix and relative tolerance
    // - output(s): false for empty or nonsquare matrices, otherwise true iff all pivots pass
    // - constraints: signed arithmetic elements
    // - pre: 0 <= tol < 1, finite square input, representable elimination arithmetic
    // - post: input unchanged, integral entries evaluated in double
    // - time complexity: O(n^3) for square matrices
    // - space complexity: O(n^2) for square matrices
    template <__linalg::matrix_view A>
    constexpr bool is_invertible(A input, long double tol = __linalg::tolerance<A>) {
        __linalg::check_tolerance(tol);
        const auto n = input.extent(0);
        if (!n || n != input.extent(1)) return false;
        auto a = __linalg::copy_matrix<__linalg::real_t<A>>(input);
        return __linalg::s_reduce_<true>(a, false, tol) == a.row_size();
    }

    // rank
    // - Count pivots after partial pivoting
    // - input(s): finite matrix and relative tolerance
    // - output(s): size_t
    // - constraints: rank two, 0 <= tol < 1
    // - pre: nonempty readable views, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(mn min(m, n))
    // - space complexity: O(mn)
    template <__linalg::matrix_view A>
    constexpr auto rank(A input, long double tol = __linalg::tolerance<A>) {
        __linalg::check_tolerance(tol);
        auto a = __linalg::copy_matrix<__linalg::real_t<A>>(input);
        return __linalg::s_reduce_(a, false, tol);
    }

    // row_echelon
    // - Eliminate below each pivot
    // - input(s): finite matrix and relative tolerance
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: rank two, 0 <= tol < 1
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(mn min(m, n))
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::matrix_view A, typename O>
        requires __linalg::output_for<O, __linalg::real_t<A>, A>
    constexpr void row_echelon(A input, long double tol, O out) {
        __linalg::check_output(out, input.extent(0), input.extent(1));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::row_echelon_into<false>(input, tol, dst);
        }, input);
    }

    template <__linalg::matrix_view A, typename O>
        requires __linalg::output_for<O, __linalg::real_t<A>, A>
    constexpr void row_echelon(A input, O out) {
        linalg::row_echelon(input, __linalg::tolerance<A>, out);
    }

    // reduced_row_echelon
    // - Normalize pivots and eliminate above and below
    // - input(s): finite matrix and relative tolerance
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: rank two, 0 <= tol < 1
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(mn min(m, n))
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::matrix_view A, typename O>
        requires __linalg::output_for<O, __linalg::real_t<A>, A>
    constexpr void reduced_row_echelon(A input, long double tol, O out) {
        __linalg::check_output(out, input.extent(0), input.extent(1));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::row_echelon_into<true>(input, tol, dst);
        }, input);
    }

    template <__linalg::matrix_view A, typename O>
        requires __linalg::output_for<O, __linalg::real_t<A>, A>
    constexpr void reduced_row_echelon(A input, O out) {
        linalg::reduced_row_echelon(input, __linalg::tolerance<A>, out);
    }

    // determinant
    // - Use checked Bareiss updates or pivoted floating elimination
    // - input(s): finite square matrix
    // - output(s): element type
    // - constraints: square shape
    // - pre: nonempty readable views, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n^3)
    // - space complexity: O(n^2)
    template <__linalg::square_view A>
    constexpr auto determinant(A a) {
        using T = typename A::value_type;
        const std::size_t n = a.extent(0);
        __linalg::check_equal(n, a.extent(1));
        if (n == 1) return T(a[0, 0]);
        if (n == 2) {
            const T x[] { T(a[0, 0]), T(a[0, 1]), T(a[1, 0]), T(a[1, 1]) };
            if constexpr (std::integral<T>)
                return __linalg::s_minor_(x[0], x[1], x[2], x[3], T(1));
            else {
                // Pivot before dividing to avoid forming two large products.
                if (std::abs(x[2]) > std::abs(x[0]))
                    return -x[2] * (x[1] - (x[0] / x[2]) * x[3]);
                if (!x[0]) return T {};
                return x[0] * (x[3] - (x[2] / x[0]) * x[1]);
            }
        }

        bool upper = true, lower = true;
        for (std::size_t i = 1; i < n && (upper || lower); ++i)
            for (std::size_t j = 0; j < i && (upper || lower); ++j) {
                upper = upper && T(a[i, j]) == 0;
                lower = lower && T(a[j, i]) == 0;
            }
        if (upper || lower) {
            for (std::size_t i = 0; i < n; ++i)
                if (!T(a[i, i])) return T {};
            T product = 1;
            for (std::size_t i = 0; i < n; ++i) {
                if constexpr (std::integral<T>) {
                    if (__builtin_mul_overflow(product, T(a[i, i]), &product))
                        std::__throw_overflow_error("linalg: determinant overflow");
                } else product *= T(a[i, i]);
            }
            return product;
        }
        if (n <= 4) {
            T local[16];
            for (std::size_t i = 0; i < n; ++i)
                for (std::size_t j = 0; j < n; ++j)
                    local[i * n + j] = T(a[i, j]);
            return __linalg::s_det_eliminate_(local, n);
        }
        auto work = __linalg::copy_matrix<T>(a);
        return __linalg::s_det_eliminate_(work.view().data_handle(), n);
    }

    // solve
    // - Solve A X = B using partial pivoting
    // - input(s): finite nonsingular A and vector or matrix B
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: square A, B has n rows and p columns (one for a vector)
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(n^3 + n^2 p)
    // - space complexity: O(n^2) plus result-sized scratch when staged
    template <__linalg::square_view A, typename B, typename O>
        requires __linalg::solvable<A, B> &&
                 __linalg::output_for<O, std::common_type_t<__linalg::real_t<A>, typename B::value_type>, B> &&
                 __linalg::solvable<A, O>
    constexpr void solve(A input, B rhs, O out) {
        __linalg::check_equal(input.extent(0), input.extent(1));
        __linalg::check_equal(input.extent(0), rhs.extent(0));
        if constexpr (__linalg::matrix_view<B>)
            __linalg::check_output(out, rhs.extent(0), rhs.extent(1));
        else
            __linalg::check_output(out, rhs.extent(0));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::solve_result_into(input, rhs, dst);
        }, input, rhs);
    }

    // inversed
    // - Solve against the identity
    // - input(s): finite nonsingular matrix
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: square shape
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(n^3)
    // - space complexity: O(n^2) plus result-sized scratch when staged
    template <__linalg::square_view A, typename O>
        requires __linalg::output_for<O, __linalg::real_t<A>, A> && __linalg::square_view<O>
    constexpr void inversed(A input, O out) {
        __linalg::check_equal(input.extent(0), input.extent(1));
        __linalg::check_output(out, input.extent(0), input.extent(1));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::inversed_into(input, dst);
        }, input);
    }

    // trace
    // - Sum the main diagonal
    // - input(s): matrix
    // - output(s): element type
    // - constraints: square shape
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <typename T, std::size_t R, std::size_t C>
        requires (__linalg::compatible<R, C>)
    constexpr auto trace(const basic_mat<T, R, C>& lhs) {
        return linalg::trace(lhs.get_mdspan());
    }

    // transposed
    // - Copy in transposed order
    // - input(s): m x n matrix
    // - output(s): n x m matrix
    // - constraints: rank two
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(mn)
    // - space complexity: O(mn)
    template <typename T, std::size_t R, std::size_t C>
    constexpr auto transposed(const basic_mat<T, R, C>& lhs) {
        auto a = lhs.get_mdspan();
        using F = T;
        auto out = __linalg::make_matrix<F, C, R>(a.extent(1), a.extent(0));
        __linalg::transposed_into(a, out.get_mdspan());
        return out;
    }

    // multiply
    // - Apply a matrix to a column vector
    // - input(s): m x n matrix and length-n vector
    // - output(s): length-m common-type vector
    // - constraints: matching inner dimensions
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(mn)
    // - space complexity: O(m)
    template <typename T, std::size_t R, std::size_t C, typename U, std::size_t P>
        requires (__linalg::compatible<C, P>)
    constexpr auto multiply(const basic_mat<T, R, C>& lhs, const basic_vec<U, P>& other) {
        auto a = lhs.get_mdspan();
        auto v = other.get_mdspan();
        using F = std::common_type_t<T, U>;
        const std::size_t n = a.extent(1);
        __linalg::check_equal(n, v.extent(0));
        auto out = __linalg::make_vector<F, R>(a.extent(0));
        __linalg::multiply_into(a, v, out.get_mdspan());
        return out;
    }

    // multiply
    // - Use the blocked kernel for standard row-major storage
    // - input(s): m x k and k x n matrices
    // - output(s): m x n common-type matrix
    // - constraints: matching inner dimensions
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(mkn)
    // - space complexity: O(mn)
    template <typename T, std::size_t R, std::size_t C, typename U, std::size_t P, std::size_t Q>
        requires (__linalg::compatible<C, P>)
    constexpr auto multiply(const basic_mat<T, R, C>& lhs, const basic_mat<U, P, Q>& other) {
        auto a = lhs.get_mdspan();
        auto b = other.get_mdspan();
        using F = std::common_type_t<T, U>;
        const std::size_t m = a.extent(0), n = b.extent(1);
        __linalg::check_equal(a.extent(1), b.extent(0));
        auto out = __linalg::make_matrix<F, R, Q>(m, n);
        __linalg::multiply_into(a, b, out.get_mdspan());
        return out;
    }

    // add
    // - Add corresponding entries
    // - input(s): two matrices
    // - output(s): common-type matrix
    // - constraints: matching shapes
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(mn)
    // - space complexity: O(mn)
    template <typename T, std::size_t R, std::size_t C, typename U, std::size_t P, std::size_t Q>
        requires (__linalg::compatible<R, P> &&
                  __linalg::compatible<C, Q>)
    constexpr auto add(const basic_mat<T, R, C>& lhs, const basic_mat<U, P, Q>& other) {
        auto a = lhs.get_mdspan();
        auto b = other.get_mdspan();
        using F = std::common_type_t<T, U>;
        __linalg::check_equal(a.extent(0), b.extent(0));
        __linalg::check_equal(a.extent(1), b.extent(1));
        auto out = __linalg::make_matrix<F, R, C>(a.extent(0), a.extent(1));
        __linalg::add_into(a, b, out.get_mdspan());
        return out;
    }

    // scale
    // - Scale each entry
    // - input(s): matrix and signed scalar
    // - output(s): common-type matrix
    // - constraints: rank two
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(mn)
    // - space complexity: O(mn)
    template <typename T, std::size_t R, std::size_t C, __linalg::numeric_element U>
    constexpr auto scale(const basic_mat<T, R, C>& lhs, U scalar) {
        auto a = lhs.get_mdspan();
        using F = std::common_type_t<T, U>;
        auto out = __linalg::make_matrix<F, R, C>(a.extent(0), a.extent(1));
        __linalg::scale_into(a, scalar, out.get_mdspan());
        return out;
    }

    // is_invertible
    // - Test numerical full rank using the same relative cutoff as rank()
    // - input(s): matrix and relative tolerance
    // - output(s): false for empty or nonsquare matrices, otherwise true iff all pivots pass
    // - constraints: signed arithmetic elements
    // - pre: 0 <= tol < 1, finite square input, representable elimination arithmetic
    // - post: input unchanged, integral entries evaluated in double
    // - time complexity: O(n^3) for square matrices
    // - space complexity: O(n^2) for square matrices
    template <typename T, std::size_t R, std::size_t C>
    constexpr bool is_invertible(const basic_mat<T, R, C>& lhs, long double tol = basic_mat<T, R, C>::default_tolerance) {
        return linalg::is_invertible(lhs.get_mdspan(), tol);
    }

    // rank
    // - Count pivots after partial pivoting
    // - input(s): finite matrix and relative tolerance
    // - output(s): size_t
    // - constraints: rank two, 0 <= tol < 1
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(mn min(m, n))
    // - space complexity: O(mn)
    template <typename T, std::size_t R, std::size_t C>
    constexpr auto rank(const basic_mat<T, R, C>& lhs, long double tol = basic_mat<T, R, C>::default_tolerance) {
        return linalg::rank(lhs.get_mdspan(), tol);
    }

    // row_echelon
    // - Eliminate below each pivot
    // - input(s): finite matrix and relative tolerance
    // - output(s): real matrix
    // - constraints: rank two, 0 <= tol < 1
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(mn min(m, n))
    // - space complexity: O(mn)
    template <typename T, std::size_t R, std::size_t C>
    constexpr auto row_echelon(const basic_mat<T, R, C>& lhs, long double tol = basic_mat<T, R, C>::default_tolerance) {
        auto input = lhs.get_mdspan();
        using F = typename basic_mat<T, R, C>::real_type;
        auto out = __linalg::make_matrix<F, R, C>(input.extent(0), input.extent(1));
        __linalg::row_echelon_into<false>(input, tol, out.get_mdspan());
        return out;
    }

    // reduced_row_echelon
    // - Normalize pivots and eliminate above and below
    // - input(s): finite matrix and relative tolerance
    // - output(s): real matrix
    // - constraints: rank two, 0 <= tol < 1
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(mn min(m, n))
    // - space complexity: O(mn)
    template <typename T, std::size_t R, std::size_t C>
    constexpr auto reduced_row_echelon(const basic_mat<T, R, C>& lhs, long double tol = basic_mat<T, R, C>::default_tolerance) {
        auto input = lhs.get_mdspan();
        using F = typename basic_mat<T, R, C>::real_type;
        auto out = __linalg::make_matrix<F, R, C>(input.extent(0), input.extent(1));
        __linalg::row_echelon_into<true>(input, tol, out.get_mdspan());
        return out;
    }

    // determinant
    // - Use checked Bareiss updates or pivoted floating elimination
    // - input(s): finite square matrix
    // - output(s): element type
    // - constraints: square shape
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n^3)
    // - space complexity: O(n^2)
    template <typename T, std::size_t R, std::size_t C>
        requires (__linalg::compatible<R, C>)
    constexpr auto determinant(const basic_mat<T, R, C>& lhs) {
        return linalg::determinant(lhs.get_mdspan());
    }

    // solve
    // - Solve A X = B using partial pivoting
    // - input(s): finite nonsingular A and vector or matrix B
    // - output(s): promoted solution with shape of B
    // - constraints: square A, B has n rows and p columns (one for a vector)
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n^3 + n^2 p)
    // - space complexity: O(n^2 + np)
    template <typename T, std::size_t R, std::size_t C, typename U, std::size_t P>
        requires (__linalg::compatible<R, C> &&
                  __linalg::compatible<R, P>)
    constexpr auto solve(const basic_mat<T, R, C>& lhs, const basic_vec<U, P>& other) {
        auto input = lhs.get_mdspan();
        auto rhs = other.get_mdspan();
        using F = std::common_type_t<typename basic_mat<T, R, C>::real_type, U>;
        __linalg::check_equal(input.extent(0), input.extent(1));
        __linalg::check_equal(input.extent(0), rhs.extent(0));
        auto out = __linalg::make_vector<F, P>(rhs.extent(0));
        __linalg::solve_result_into(input, rhs, out.get_mdspan());
        return out;
    }

    // solve
    // - Solve A X = B using partial pivoting
    // - input(s): finite nonsingular A and vector or matrix B
    // - output(s): promoted solution with shape of B
    // - constraints: square A, B has n rows and p columns (one for a vector)
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n^3 + n^2 p)
    // - space complexity: O(n^2 + np)
    template <typename T, std::size_t R, std::size_t C, typename U, std::size_t P, std::size_t Q>
        requires (__linalg::compatible<R, C> &&
                  __linalg::compatible<R, P>)
    constexpr auto solve(const basic_mat<T, R, C>& lhs, const basic_mat<U, P, Q>& other) {
        auto input = lhs.get_mdspan();
        auto rhs = other.get_mdspan();
        using F = std::common_type_t<typename basic_mat<T, R, C>::real_type, U>;
        __linalg::check_equal(input.extent(0), input.extent(1));
        __linalg::check_equal(input.extent(0), rhs.extent(0));
        auto out = __linalg::make_matrix<F, P, Q>(rhs.extent(0), rhs.extent(1));
        __linalg::solve_result_into(input, rhs, out.get_mdspan());
        return out;
    }

    // inversed
    // - Solve against the identity
    // - input(s): finite nonsingular matrix
    // - output(s): real inverse
    // - constraints: square shape
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n^3)
    // - space complexity: O(n^2)
    template <typename T, std::size_t R, std::size_t C>
        requires (__linalg::compatible<R, C>)
    constexpr auto inversed(const basic_mat<T, R, C>& lhs) {
        auto input = lhs.get_mdspan();
        using F = typename basic_mat<T, R, C>::real_type;
        __linalg::check_equal(input.extent(0), input.extent(1));
        auto out = __linalg::make_matrix<F, R, C>(input.extent(0), input.extent(1));
        __linalg::inversed_into(input, out.get_mdspan());
        return out;
    }

    /// linalg::basic_mat
    template <typename T, std::size_t R, std::size_t C>
        requires __linalg::numeric_element<T> &&
                 __linalg::valid_size_for_mat<R, C>
    class basic_mat {
        // Both extents are either static or dynamic by constraint.
        // Checking the row extent alone is sufficient.
        static constexpr bool has_dynamic_storage = R == std::dynamic_extent;
        static constexpr bool is_potentially_square = has_dynamic_storage || R == C;

        static_assert(has_dynamic_storage || R <= (std::size_t(-1) - 1) / C);
        struct Shape { std::size_t rows = R, cols = C; };
        struct Fixed {};
        [[no_unique_address]] std::conditional_t<has_dynamic_storage, Shape, Fixed> m_shape_ {};
        __linalg::storage_t<T, has_dynamic_storage ? std::dynamic_extent : R * C> m_base_ {};

        // mf_check_
        // - Check matching shapes
        constexpr void mf_check_(const basic_mat& rhs) const {
            if (row_size() != rhs.row_size() || column_size() != rhs.column_size())
                std::__throw_invalid_argument("linalg: matrix shapes differ");
        }

        // mf_check_square_
        // - Check the runtime square requirement
        constexpr void mf_check_square_() const {
            if (!is_square())
                std::__throw_invalid_argument("linalg: square matrix required");
        }

      public:
        using value_type = T;
        using real_type = std::conditional_t<std::integral<T>, double, T>;
        using tolerance_type = long double;
        // Relative cutoff for numerical comparisons. Exact equality is unchanged.
        static constexpr tolerance_type default_tolerance =
            64.L * std::numeric_limits<real_type>::epsilon();
        using reference = T&;
        using const_reference = const T&;

        // basic_mat
        // - Construct a matrix
        // - output(s): m x n matrix
        // - constraints: fixed extents
        // - pre: none
        // - post: all entries are zero
        // - time complexity: O(mn)
        // - space complexity: O(mn)
        constexpr basic_mat() requires (!has_dynamic_storage) = default;

        // basic_mat
        // - Construct a matrix
        // - input(s): entries in storage order
        // - output(s): m x n matrix
        // - constraints: convertible values matching the fixed size
        // - pre: representable conversions
        // - post: entries retain argument order
        // - time complexity: O(mn)
        // - space complexity: O(mn)
        template <typename... U>
            requires (!has_dynamic_storage && sizeof...(U) == R * C && (std::convertible_to<U, T> && ...))
        constexpr basic_mat(U... x) noexcept : m_base_ { static_cast<T>(x)... } {}

        // basic_mat
        // - Construct a matrix
        // - input(s): fill tag and x
        // - output(s): m x n matrix
        // - constraints: fixed extents
        // - pre: none
        // - post: every entry equals x
        // - time complexity: O(mn)
        // - space complexity: O(mn)
        constexpr basic_mat(inplace_static_fill_t, T x) noexcept requires (!has_dynamic_storage) {
            m_base_.fill(x);
        }

        // basic_mat
        // - Construct a matrix
        // - input(s): fill tag, dimensions and optional value
        // - output(s): m x n matrix
        // - constraints: dynamic storage
        // - pre: positive representable size
        // - post: every entry equals x
        // - time complexity: O(mn)
        // - space complexity: O(mn)
        constexpr basic_mat(inplace_dynamic_fill_t, std::size_t r, std::size_t c, T x = {})
            requires has_dynamic_storage
        : m_shape_ { r, c }, m_base_(__linalg::checked_size(r, c), x) {}

        // basic_mat
        // - Construct a matrix
        // - input(s): source matrix
        // - output(s): m x n matrix
        // - constraints: compatible fixed extents or dynamic destination
        // - pre: values convertible without range errors
        // - post: shape preserved, entries converted to T
        // - time complexity: O(mn)
        // - space complexity: O(mn)
        template <typename U, std::size_t P, std::size_t Q>
            requires (has_dynamic_storage || (R == P && C == Q))
        constexpr explicit(R == P) basic_mat(const basic_mat<U, P, Q>& x) {
            if constexpr (has_dynamic_storage) {
                m_shape_ = { x.row_size(), x.column_size() };
                m_base_.resize(x.size());
            }
            for (std::size_t i = 0; i < row_size(); ++i)
                for (std::size_t j = 0; j < column_size(); ++j)
                    (*this)[i, j] = static_cast<T>(x[i, j]);
        }

        // is_always_square
        // - Check whether the fixed extents guarantee a square shape
        static consteval bool is_always_square() { return !has_dynamic_storage && R == C; }

        // static_size
        // - Query the element count (dynamic sizes are unknown)
        static consteval std::size_t static_size() { return has_dynamic_storage ? std::dynamic_extent : R * C; }

        // static_row_size
        // - Query the row count (dynamic sizes are unknown)
        static consteval std::size_t static_row_size() { return R; }

        // static_column_size
        // - Query the column count (dynamic sizes are unknown)
        static consteval std::size_t static_column_size() { return C; }

        // identity
        // - Construct an identity matrix
        // - output(s): square matrix
        // - constraints: fixed square shape
        // - pre: positive representable order
        // - post: ones on the diagonal and zeros elsewhere
        // - time complexity: O(n^2)
        // - space complexity: O(n^2)
        static constexpr basic_mat identity() requires (is_always_square()) {
            basic_mat result {};
            for (std::size_t i = 0; i < R; ++i)
                result[i, i] = 1;
            return result;
        }

        // identity
        // - Construct an identity matrix
        // - input(s): order n
        // - output(s): square matrix
        // - constraints: dynamic storage
        // - pre: positive representable order
        // - post: ones on the diagonal and zeros elsewhere
        // - time complexity: O(n^2)
        // - space complexity: O(n^2)
        static constexpr basic_mat identity(std::size_t n) requires has_dynamic_storage {
            basic_mat result(inplace_dynamic_fill, n, n);
            for (std::size_t i = 0; i < n; ++i)
                result[i, i] = 1;
            return result;
        }

        // size
        // - Query the element count
        constexpr std::size_t size() const noexcept { return m_base_.size(); }

        // row_size
        // - Query the row count
        constexpr std::size_t row_size() const noexcept {
            if constexpr (has_dynamic_storage) return size() ? m_shape_.rows : 0;
            else return R;
        }

        // column_size
        // - Query the column count
        constexpr std::size_t column_size() const noexcept {
            if constexpr (has_dynamic_storage) return size() ? m_shape_.cols : 0;
            else return C;
        }

        // operator[]
        // - Access one element without bounds checks
        // - input(s): i and j
        // - output(s): T&
        constexpr T& operator[](std::size_t i, std::size_t j) noexcept {
            return m_base_[i * column_size() + j];
        }
        constexpr const T& operator[](std::size_t i, std::size_t j) const noexcept {
            return m_base_[i * column_size() + j];
        }

        // get_mdspan
        // - Borrow the underlying storage
        // - output(s): rank-two mdspan
        // - constraints: signed arithmetic elements
        // - pre: storage remains valid throughout use
        // - post: aliases owner storage and preserves element constness
        // - time complexity: O(1)
        // - space complexity: O(1)
        constexpr auto get_mdspan() noexcept {
            return std::mdspan<T, std::extents<std::size_t, R, C>>(m_base_.data(), row_size(), column_size());
        }
        constexpr auto get_mdspan() const noexcept {
            return std::mdspan<const T, std::extents<std::size_t, R, C>>(m_base_.data(), row_size(), column_size());
        }

        // row
        // - Borrow a matrix slice
        // - input(s): row index i
        // - output(s): rank-one mdspan
        // - constraints: owner must be an lvalue
        // - pre: storage remains valid throughout use, valid slice required
        // - post: aliases owner storage and preserves element constness
        // - time complexity: O(1)
        // - space complexity: O(1)
        constexpr auto row(std::size_t i) & {
            if (i >= row_size()) std::__throw_out_of_range("linalg: row");
            return std::submdspan(get_mdspan(), i, std::full_extent);
        }
        constexpr auto row(std::size_t i) const& {
            if (i >= row_size()) std::__throw_out_of_range("linalg: row");
            return std::submdspan(get_mdspan(), i, std::full_extent);
        }

        auto row(std::size_t) const&& = delete;

      private:
        // mf_diag_
        // - Borrow a matrix slice
        // - input(s): matrix mdspan and signed offset
        // - output(s): rank-one mdspan
        // - constraints: owner must be an lvalue
        // - pre: storage remains valid throughout use, valid slice required
        // - post: aliases owner storage and preserves element constness
        // - time complexity: O(1)
        // - space complexity: O(1)
        template <typename M>
        constexpr auto mf_diag_(M m, std::ptrdiff_t offset) const {
            auto i = offset < 0 ? 0uz - std::size_t(offset) : 0uz;
            auto j = offset > 0 ? std::size_t(offset) : 0uz;
            if (i >= row_size() || j >= column_size())
                std::__throw_out_of_range("linalg: diagonal");
            using Ext = std::dextents<std::size_t, 1>;
            using View = std::mdspan<typename M::element_type, Ext, std::layout_stride>;
            Ext count(std::min(row_size() - i, column_size() - j));
            std::array step { m.stride(0) + m.stride(1) };
            return View(m.data_handle() + m.mapping()(i, j), typename View::mapping_type(count, step));
        }

      public:
        // column
        // - Borrow a matrix slice
        // - input(s): column index j
        // - output(s): rank-one mdspan
        // - constraints: owner must be an lvalue
        // - pre: storage remains valid throughout use, valid slice required
        // - post: aliases owner storage and preserves element constness
        // - time complexity: O(1)
        // - space complexity: O(1)
        constexpr auto column(std::size_t j) & {
            if (j >= column_size()) std::__throw_out_of_range("linalg: column");
            return std::submdspan(get_mdspan(), std::full_extent, j);
        }
        constexpr auto column(std::size_t j) const& {
            if (j >= column_size()) std::__throw_out_of_range("linalg: column");
            return std::submdspan(get_mdspan(), std::full_extent, j);
        }

        auto column(std::size_t) const&& = delete;

        // diagonal
        // - Borrow a matrix slice
        // - input(s): signed offset k, positive above the main diagonal
        // - output(s): rank-one mdspan
        // - constraints: owner must be an lvalue
        // - pre: storage remains valid throughout use, valid slice required
        // - post: aliases owner storage and preserves element constness
        // - time complexity: O(1)
        // - space complexity: O(1)
        constexpr auto diagonal(std::ptrdiff_t k = 0) & { return mf_diag_(get_mdspan(), k); }
        constexpr auto diagonal(std::ptrdiff_t k = 0) const& { return mf_diag_(get_mdspan(), k); }

        auto diagonal(std::ptrdiff_t = 0) const&& = delete;

        // operator+=
        // - Add corresponding entries
        // - input(s): two matrixs
        // - output(s): *this by reference
        // - constraints: signed arithmetic elements
        // - pre: matching shapes and representable arithmetic
        // - post: left operand updated
        // - time complexity: O(mn)
        // - space complexity: O(1)
        constexpr basic_mat& operator+=(const basic_mat& rhs) {
            mf_check_(rhs);
            __linalg::add_in_place(m_base_.data(), rhs.m_base_.data(), size());
            return *this;
        }

        // operator+
        // - Add corresponding entries
        // - input(s): two matrixs
        // - output(s): same-type matrix
        // - constraints: signed arithmetic elements
        // - pre: matching shapes and representable arithmetic
        // - post: result preserves shape
        // - time complexity: O(mn)
        // - space complexity: O(mn)
        friend constexpr basic_mat operator+(basic_mat lhs, const basic_mat& rhs) {
            lhs += rhs;
            return lhs;
        }

        // operator-=
        // - Subtract corresponding entries
        // - input(s): two matrixs
        // - output(s): *this by reference
        // - constraints: signed arithmetic elements
        // - pre: matching shapes and representable arithmetic
        // - post: left operand updated
        // - time complexity: O(mn)
        // - space complexity: O(1)
        constexpr basic_mat& operator-=(const basic_mat& rhs) {
            mf_check_(rhs);
            __linalg::subtract_in_place(m_base_.data(), rhs.m_base_.data(), size());
            return *this;
        }

        // operator-
        // - Subtract corresponding entries
        // - input(s): two matrixs
        // - output(s): same-type matrix
        // - constraints: signed arithmetic elements
        // - pre: matching shapes and representable arithmetic
        // - post: result preserves shape
        // - time complexity: O(mn)
        // - space complexity: O(mn)
        friend constexpr basic_mat operator-(basic_mat lhs, const basic_mat& rhs) {
            lhs -= rhs;
            return lhs;
        }

        // operator*=
        // - Scale every entry
        // - input(s): matrix and scalar
        // - output(s): *this by reference
        // - constraints: signed arithmetic elements
        // - pre: representable arithmetic
        // - post: left operand updated
        // - time complexity: O(mn)
        // - space complexity: O(1)
        constexpr basic_mat& operator*=(T rhs) {
            __linalg::scale_in_place(m_base_.data(), size(), rhs);
            return *this;
        }

        friend constexpr basic_mat operator*(basic_mat lhs, T rhs) {
            lhs *= rhs;
            return lhs;
        }

        friend constexpr basic_mat operator*(T lhs, basic_mat rhs) {
            rhs *= lhs;
            return rhs;
        }

        // operator-
        // - Negate all entries
        // - input(s): matrix
        // - output(s): same-type matrix
        // - constraints: signed arithmetic elements
        // - pre: representable arithmetic
        // - post: result preserves shape
        // - time complexity: O(mn)
        // - space complexity: O(mn)
        friend constexpr basic_mat operator-(basic_mat x) {
            __linalg::negate_in_place(x.m_base_.data(), x.size());
            return x;
        }

        // operator==
        // - Compare shape and entries exactly
        // - input(s): two operands
        // - output(s): bool
        // - constraints: same specialization
        // - pre: none
        // - post: operands unchanged
        // - time complexity: O(mn)
        // - space complexity: O(1)
        friend constexpr bool operator==(const basic_mat& a, const basic_mat& b) {
            return a.row_size() == b.row_size() && a.column_size() == b.column_size() && a.m_base_ == b.m_base_;
        }

        // operator*
        // - Multiply matrices
        // - input(s): left m x k and right k x n matrices
        // - output(s): m x n common-type matrix
        // - constraints: compatible inner extents
        // - pre: matching inner dimensions and representable arithmetic
        // - post: operands unchanged
        // - time complexity: O(mkn)
        // - space complexity: O(mn)
        template <typename U, std::size_t P, std::size_t Q>
            requires (has_dynamic_storage || P == std::dynamic_extent || C == P)
        constexpr auto operator*(const basic_mat<U, P, Q>& b) const {
            return linalg::multiply(*this, b);
        }

        // set_multiplied
        // - Right-multiply this matrix in place
        // - input(s): square matrix rhs
        // - output(s): reference to *this
        // - constraints: square static extents or dynamic extents
        // - pre: compatible square dimensions and representable arithmetic
        // - post: *this contains the original matrix multiplied by rhs
        // - time complexity: O(n^3)
        // - space complexity: O(n), or O(n^2) for self-multiplication
        constexpr basic_mat& set_multiplied(const basic_mat& rhs) requires is_potentially_square {
            mf_check_square_();
            mf_check_(rhs);

            if (this == &rhs)
                return *this = *this * rhs;

            const auto n = row_size();

            __linalg::storage_t<T, C> buffer {};

            if constexpr (has_dynamic_storage)
                buffer.resize(n);

            for (std::size_t i = 0; i < n; ++i) {
                T* dst = m_base_.data() + i * n;

                for (std::size_t j = 0; j < n; ++j) {
                    buffer[j] = dst[j];
                    dst[j] = T {};
                }

                __linalg::multiply_impl(
                    buffer.data(),
                    rhs.m_base_.data(),
                    dst,
                    1, n, n
                );
            }

            return *this;
        }

        // operator*=
        // - Multiply matrices
        // - input(s): left m x k and right k x n matrices
        // - output(s): updated *this
        // - constraints: square fixed extents or dynamic
        // - pre: matching inner dimensions and representable arithmetic
        // - post: replace left operand
        // - time complexity: O(mkn)
        // - space complexity: O(mn)
        constexpr basic_mat& operator*=(const basic_mat& b) requires is_potentially_square {
            return set_multiplied(b);
        }

        // operator*
        // - Apply a matrix to a vector
        // - input(s): m x n matrix and length-n vector
        // - output(s): common-type length-m vector
        // - constraints: compatible inner extents
        // - pre: matching inner dimensions and representable arithmetic
        // - post: operands unchanged
        // - time complexity: O(mn)
        // - space complexity: O(m)
        template <typename U, std::size_t N>
            requires (has_dynamic_storage || N == std::dynamic_extent || C == N)
        constexpr auto operator*(const basic_vec<U, N>& v) const {
            return linalg::multiply(*this, v);
        }

        // is_square
        constexpr bool is_square() const noexcept { return row_size() == column_size(); }

        // is_zero
        // - Test zero structure
        // - output(s): bool
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: exact comparison, no tolerance
        // - time complexity: O(mn)
        // - space complexity: O(1)
        constexpr bool is_zero() const noexcept {
            // Keep the common immediate failure cheap. Full SIMD blocks
            // accelerate long zero prefixes without changing NaN comparisons.
            const auto n = m_base_.size();
            std::size_t i = 0;
            if constexpr (std::same_as<T, float> || std::same_as<T, double>) {
                if !consteval {
                    using V = std::simd::vec<T>;
                    constexpr std::ptrdiff_t width = V::size();
                    if (n >= 32) {
                        if (m_base_[0] != 0) return false;
                        for (; i + width <= n; i += width) {
                            auto v = std::simd::unchecked_load<V>(m_base_.data() + i, width);
                            if (std::simd::any_of(v != V(T{}))) return false;
                        }
                    }
                }
            }
            for (; i < n; ++i)
                if (m_base_[i] != 0) return false;
            return true;
        }

        // is_upper_triangular
        // - Test upper triangular structure
        // - output(s): bool
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: exact comparison, no tolerance
        // - time complexity: O(mn)
        // - space complexity: O(1)
        constexpr bool is_upper_triangular() const noexcept {
            if (!is_square()) return false;
            for (std::size_t i = 1; i < row_size(); ++i)
                for (std::size_t j = 0; j < i; ++j)
                    if ((*this)[i, j] != 0) return false;
            return true;
        }

        // is_lower_triangular
        // - Test lower triangular structure
        // - output(s): bool
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: exact comparison, no tolerance
        // - time complexity: O(mn)
        // - space complexity: O(1)
        constexpr bool is_lower_triangular() const noexcept {
            if (!is_square()) return false;
            for (std::size_t i = 1; i < row_size(); ++i)
                for (std::size_t j = 0; j < i; ++j)
                    if ((*this)[j, i] != 0) return false;
            return true;
        }

        // is_triangular
        // - Test triangular structure
        // - output(s): bool
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: exact comparison, no tolerance
        // - time complexity: O(mn)
        // - space complexity: O(1)
        constexpr bool is_triangular() const noexcept {
            return is_upper_triangular() || is_lower_triangular();
        }

        // is_diagonal
        // - Test diagonal structure
        // - output(s): bool
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: exact comparison, no tolerance
        // - time complexity: O(mn)
        // - space complexity: O(1)
        constexpr bool is_diagonal() const noexcept {
            for (std::size_t i = 0; i < row_size(); ++i)
                for (std::size_t j = 0; j < column_size(); ++j)
                    if (i != j && (*this)[i, j] != 0) return false;
            return true;
        }

        // is_identity
        // - Test identity structure
        // - output(s): bool
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: exact comparison, no tolerance
        // - time complexity: O(mn)
        // - space complexity: O(1)
        constexpr bool is_identity() const noexcept {
            if (!is_square() || !is_diagonal()) return false;
            for (std::size_t i = 0; i < row_size(); ++i)
                if ((*this)[i, i] != 1) return false;
            return true;
        }

        // is_symmetric
        // - Test symmetric structure
        // - output(s): bool
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: exact comparison, no tolerance
        // - time complexity: O(mn)
        // - space complexity: O(1)
        constexpr bool is_symmetric() const noexcept {
            if (!is_square()) return false;
            for (std::size_t i = 1; i < row_size(); ++i)
                for (std::size_t j = 0; j < i; ++j)
                    if ((*this)[i, j] != (*this)[j, i]) return false;
            return true;
        }

        // set_applied_each
        // - Transform entries in row-major order
        // - input(s): callable f
        // - output(s): *this by reference
        // - constraints: f(T&) returns a value convertible to T
        // - pre: callback preserves storage
        // - post: each entry replaced by its callback result
        // - time complexity: O(mn) invocations
        // - space complexity: O(1)
        template <typename F>
            requires std::is_invocable_r_v<T, F&, T&>
        constexpr basic_mat& set_applied_each(F&& f) {
            for (auto& x : m_base_)
                x = gold::invoke(f, x);
            return *this;
        }

        // applied_each
        // - Transform entries in row-major order
        // - input(s): callable f
        // - output(s): transformed copy
        // - constraints: f(T&) returns a value convertible to T
        // - pre: callback preserves storage
        // - post: each entry replaced by its callback result
        // - time complexity: O(mn) invocations
        // - space complexity: O(mn)
        template <typename F>
            requires std::is_invocable_r_v<T, F&, T&>
        constexpr basic_mat applied_each(F&& f) const {
            auto copy = *this;
            copy.set_applied_each(f);
            return copy;
        }

        // transposed
        // - Exchange rows and columns
        // - output(s): n x m matrix
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: entry (j, i) equals original (i, j)
        // - time complexity: O(mn)
        // - space complexity: O(mn)
        constexpr auto transposed() const {
            return linalg::transposed(*this);
        }

        // set_transposed
        // - Exchange rows and columns
        // - output(s): *this by reference
        // - constraints: fixed square or dynamic
        // - pre: none
        // - post: entry (j, i) equals original (i, j)
        // - time complexity: O(mn)
        // - space complexity: O(1) for square, O(mn) otherwise
        constexpr basic_mat& set_transposed() requires is_potentially_square {
            if constexpr (has_dynamic_storage)
                if (!is_square()) return *this = transposed();
            for (std::size_t i = 1; i < row_size(); ++i)
                for (std::size_t j = 0; j < i; ++j)
                    std::swap((*this)[i, j], (*this)[j, i]);
            return *this;
        }

        // trace
        // - Sum diagonal entries
        // - output(s): T
        // - constraints: fixed square or dynamic
        // - pre: square with representable partial sums
        // - post: operands unchanged
        // - time complexity: O(n)
        // - space complexity: O(1)
        constexpr T trace() const requires is_potentially_square {
            return linalg::trace(*this);
        }

        // is_invertible
        // - Test numerical full rank using the same relative cutoff as rank()
        // - input(s): matrix and relative tolerance
        // - output(s): false for empty or nonsquare matrices, otherwise true iff all pivots pass
        // - constraints: signed arithmetic elements
        // - pre: 0 <= tol < 1, finite square input, representable elimination arithmetic
        // - post: input unchanged, integral entries evaluated in double
        // - time complexity: O(n^3) for square matrices
        // - space complexity: O(n^2) for square matrices
        constexpr bool is_invertible(tolerance_type tol = default_tolerance) const {
            return linalg::is_invertible(*this, tol);
        }

        // rank
        // - Count numerical pivots
        // - input(s): relative tolerance
        // - output(s): pivot count
        // - constraints: signed arithmetic elements
        // - pre: finite entries and 0 <= tol < 1
        // - post: source unchanged
        // - time complexity: O(mn min(m, n))
        // - space complexity: O(mn)
        constexpr std::size_t rank(tolerance_type tol = default_tolerance) const {
            return linalg::rank(*this, tol);
        }

        // row_echelon
        // - Compute row-echelon form
        // - input(s): relative tolerance
        // - output(s): real_type matrix
        // - constraints: signed arithmetic elements
        // - pre: finite entries and 0 <= tol < 1
        // - post: source unchanged
        // - time complexity: O(mn min(m, n))
        // - space complexity: O(mn)
        constexpr auto row_echelon(tolerance_type tol = default_tolerance) const {
            return linalg::row_echelon(*this, tol);
        }

        // reduced_row_echelon
        // - Compute reduced row-echelon form
        // - input(s): relative tolerance
        // - output(s): real_type matrix
        // - constraints: signed arithmetic elements
        // - pre: finite entries and 0 <= tol < 1
        // - post: source unchanged
        // - time complexity: O(mn min(m, n))
        // - space complexity: O(mn)
        constexpr auto reduced_row_echelon(tolerance_type tol = default_tolerance) const {
            return linalg::reduced_row_echelon(*this, tol);
        }

        // determinant
        // - Use Bareiss elimination for integers and partial pivoting for reals
        // - output(s): determinant in T
        // - constraints: fixed square or dynamic
        // - pre: finite square matrix
        // - post: input unchanged, checked integer overflow throws overflow_error
        // - time complexity: O(n^3)
        // - space complexity: O(n^2)
        // Orders 1 and 2 take O(1). Triangular inputs take O(n^2) time and O(1) extra space.
        constexpr T determinant() const requires is_potentially_square {
            return linalg::determinant(*this);
        }

        // solve
        // - Solve A X = rhs
        // - input(s): n x p matrix
        // - output(s): promoted solution with RHS shape
        // - constraints: fixed square or dynamic
        // - pre: finite nonsingular square input and compatible RHS
        // - post: zero pivot throws domain_error
        // - time complexity: O(n^3 + n^2 p)
        // - space complexity: O(n^2 + np)
        template <typename U, std::size_t P, std::size_t Q>
            requires (is_potentially_square && (has_dynamic_storage || P == R || P == std::dynamic_extent))
        constexpr auto solve(const basic_mat<U, P, Q>& rhs) const {
            return linalg::solve(*this, rhs);
        }

        // solve
        // - Solve A X = rhs
        // - input(s): length-n vector
        // - output(s): promoted solution with RHS shape
        // - constraints: fixed square or dynamic
        // - pre: finite nonsingular square input and compatible RHS
        // - post: zero pivot throws domain_error
        // - time complexity: O(n^3)
        // - space complexity: O(n^2)
        template <typename U, std::size_t N>
            requires (is_potentially_square && (has_dynamic_storage || N == R || N == std::dynamic_extent))
        constexpr auto solve(const basic_vec<U, N>& rhs) const {
            return linalg::solve(*this, rhs);
        }

        // inversed
        // - Compute the inverse by solving against identity
        // - output(s): real_type matrix
        // - constraints: fixed square or dynamic
        // - pre: finite nonsingular square input
        // - post: zero pivot throws domain_error
        // - time complexity: O(n^3)
        // - space complexity: O(n^2)
        constexpr auto inversed() const requires is_potentially_square {
            return linalg::inversed(*this);
        }

        // set_inversed
        // - Compute the inverse by solving against identity
        // - output(s): *this by reference
        // - constraints: floating-point square storage
        // - pre: finite nonsingular square input
        // - post: replace only after success
        // - time complexity: O(n^3)
        // - space complexity: O(n^2)
        constexpr basic_mat& set_inversed() requires (is_potentially_square && std::floating_point<T>) {
            return *this = inversed();
        }

      private:
        using Work = std::vector<long double>;

        // mf_check_finite_
        // - Check for nonfinite entries
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: nonfinite entries throw domain_error
        // - time complexity: O(mn)
        // - space complexity: O(1)
        constexpr void mf_check_finite_() const {
            if constexpr (std::floating_point<T>)
                for (auto x : m_base_)
                    if (!std::isfinite(x))
                        std::__throw_domain_error("linalg: expected finite entries");
        }

        // s_sylvester_rank_
        // - Compute rank of X -> AX - XB
        // - input(s): A, B and tolerance
        // - output(s): numerical rank
        // - constraints: signed arithmetic elements
        // - pre: finite square matrices of equal order and valid tolerance
        // - post: operands unchanged
        // - time complexity: O(n^6)
        // - space complexity: O(n^4)
        static constexpr std::size_t s_sylvester_rank_(const basic_mat& a, const basic_mat& b,
                                                       tolerance_type tol) {
            const auto n = a.row_size(), d = a.size();
            Work m(__linalg::checked_size(d, d));
            long double scale = 0;
            for (std::size_t i = 0; i < n; ++i)
                for (std::size_t j = 0; j < n; ++j) {
                    auto row = (i * n + j) * d;
                    for (std::size_t k = 0; k < n; ++k) {
                        m[row + k * n + j] += a[i, k];
                        m[row + i * n + k] -= b[k, j];
                    }
                }
            for (auto x : m) scale = std::max(scale, std::abs(x));
            std::size_t r = 0;
            for (std::size_t j = 0; j < d && r < d; ++j) {
                auto p = r;
                for (auto i = r + 1; i < d; ++i)
                    if (std::abs(m[i * d + j]) > std::abs(m[p * d + j])) p = i;
                if (std::abs(m[p * d + j]) <= tol * scale) continue;
                for (auto k = j; k < d; ++k) std::swap(m[p * d + k], m[r * d + k]);
                for (auto i = r + 1; i < d; ++i) {
                    auto f = m[i * d + j] / m[r * d + j];
                    if (f)
                        for (auto k = j; k < d; ++k)
                            m[i * d + k] -= f * m[r * d + k];
                }
                ++r;
            }
            return r;
        }

        // mf_trace_form_
        // - Test definiteness of the real trace form
        // - input(s): strict flag and relative tolerance
        // - output(s): numerical bool
        // - constraints: signed arithmetic elements
        // - pre: finite entries and 0 <= tol < 1
        // - post: nonsquare matrices give false
        // - time complexity: O(n^4)
        // - space complexity: O(n^3)
        constexpr bool mf_trace_form_(bool strict, tolerance_type tol) const {
            __linalg::check_tolerance(tol);
            if (!is_square() || !size()) return false;
            mf_check_finite_();
            if (is_symmetric() || (!strict && is_triangular())) return true;
            const auto n = row_size(), d = size();
            Work a(m_base_.begin(), m_base_.end()), v(d);
            long double scale = 0;
            for (std::size_t i = 0; i < n; ++i) a[i * n + i] -= m_base_[0];
            for (auto x : a) scale = std::max(scale, std::abs(x));
            if (!scale) return true;
            for (auto& x : a) x /= scale;
            for (std::size_t i = 0; i < n; ++i) v[i * n + i] = 1;
            std::vector<Work> basis;
            while (basis.size() < n) {
                for (int pass = 0; pass < 2; ++pass)
                    for (const auto& q : basis) {
                        long double f = 0;
                        for (std::size_t i = 0; i < d; ++i) f += q[i] * v[i];
                        for (std::size_t i = 0; i < d; ++i) v[i] -= f * q[i];
                    }
                long double norm = 0;
                for (auto x : v) norm += x * x;
                norm = std::sqrt(norm);
                if (norm <= tol) break;
                for (auto& x : v) x /= norm;
                basis.push_back(v);
                if (basis.size() == n) break;
                std::fill(v.begin(), v.end(), 0);
                for (std::size_t i = 0; i < n; ++i)
                    for (std::size_t k = 0; k < n; ++k)
                        for (std::size_t j = 0; j < n; ++j)
                            v[i * n + j] += a[i * n + k] * basis.back()[k * n + j];
            }
            const auto m = basis.size();
            Work g(m * m);
            for (std::size_t p = 0; p < m; ++p)
                for (std::size_t q = 0; q < m; ++q)
                    for (std::size_t i = 0; i < n; ++i)
                        for (std::size_t j = 0; j < n; ++j)
                            g[p * m + q] += basis[p][i * n + j] * basis[q][j * n + i];
            for (std::size_t k = 0; k < m; ++k) {
                auto p = k;
                for (auto i = k + 1; i < m; ++i)
                    if (g[i * m + i] > g[p * m + p]) p = i;
                if (g[p * m + p] <= tol) {
                    if (strict) return false;
                    for (auto i = k; i < m; ++i)
                        for (auto j = k; j < m; ++j)
                            if (std::abs(g[i * m + j]) > tol) return false;
                    return true;
                }
                for (auto i = k; i < m; ++i) std::swap(g[k * m + i], g[p * m + i]);
                for (auto i = k; i < m; ++i) std::swap(g[i * m + k], g[i * m + p]);
                for (auto i = k + 1; i < m; ++i)
                    for (auto j = k + 1; j < m; ++j)
                        g[i * m + j] -= g[i * m + k] * g[k * m + j]/g[k * m + k];
            }
            return true;
        }

      public:
        static constexpr tolerance_type predicate_tolerance = 1e-12L;

        // is_triangularizable
        // - Test triangularizability over the reals
        // - input(s): relative tolerance
        // - output(s): numerical bool
        // - constraints: signed arithmetic elements
        // - pre: finite entries and 0 <= tol < 1
        // - post: nonsquare matrices give false
        // - time complexity: O(n^4)
        // - space complexity: O(n^3)
        constexpr bool is_triangularizable(tolerance_type tol = predicate_tolerance) const {
            return mf_trace_form_(false, tol);
        }

        // is_diagonalizable
        // - Test diagonalizability over the reals
        // - input(s): relative tolerance
        // - output(s): numerical bool
        // - constraints: signed arithmetic elements
        // - pre: finite entries and 0 <= tol < 1
        // - post: nonsquare matrices give false
        // - time complexity: O(n^4)
        // - space complexity: O(n^3)
        constexpr bool is_diagonalizable(tolerance_type tol = predicate_tolerance) const {
            return mf_trace_form_(true, tol);
        }

        // is_similar
        // - Compare Sylvester nullities
        // - input(s): second matrix and relative tolerance
        // - output(s): numerical bool
        // - constraints: signed arithmetic elements
        // - pre: finite entries and 0 <= tol < 1
        // - post: nonsquare matrices give false
        // - time complexity: O(n^6)
        // - space complexity: O(n^4)
        constexpr bool is_similar(const basic_mat& b, tolerance_type tol = predicate_tolerance) const {
            __linalg::check_tolerance(tol);
            if (!size() || !is_square() || !b.is_square() || size() != b.size()) return false;
            mf_check_finite_();
            b.mf_check_finite_();
            if (*this == b) return true;
            // The corresponding nullities are inner products of Jordan
            // block-count profiles. Equality below tests zero squared distance.
            return s_sylvester_rank_(*this, *this, tol) + s_sylvester_rank_(b, b, tol)
                == 2 * s_sylvester_rank_(*this, b, tol);
        }

        // TODO: add eigenvalues and eigenvectors later
    };

} // namespace gold::math::linalg

#endif // __GOLD_BITS_LINALG_MATRIX_HPP
