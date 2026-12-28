// <gold/bits/numeric/fp_comparison.hpp> - gold++ library

// Copyright (C) [ 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_NUMERIC_FP_COMPARISON_HPP
#define __GOLD_BITS_NUMERIC_FP_COMPARISON_HPP

#include <cmath>
#include <concepts>
#include <limits>
#include <type_traits>

namespace gold {

    // tolerance
    // - Absolute and relative thresholds for scalar floating-point comparisons
    // - Both thresholds must be finite and nonnegative
    template <std::floating_point T>
    struct tolerance {
        T absolute{};
        T relative{};
    };

    // default_tolerance
    // - Allow four epsilon units of relative error and use the minimum normal
    //   value as the absolute threshold for comparisons near zero.
    // - Applications with a known zero scale can supply their own absolute threshold.
    template <std::floating_point T>
    inline constexpr tolerance<T> default_tolerance{std::numeric_limits<T>::min(),
                                                    T(4) * std::numeric_limits<T>::epsilon()};

    namespace __numeric {

        // The GCC builtins also support constant evaluation for float and long double.
        template <std::floating_point T>
        constexpr T split_exponent(T value, int& exponent) noexcept {
            if constexpr (std::same_as<T, float>)
                return __builtin_frexpf(value, &exponent);
            else if constexpr (std::same_as<T, double>)
                return __builtin_frexp(value, &exponent);
            else if constexpr (std::same_as<T, long double>)
                return __builtin_frexpl(value, &exponent);
            else
                return std::frexp(value, &exponent);
        }

        template <std::floating_point T>
        constexpr T scale_exponent(T value, int exponent) noexcept {
            if constexpr (std::same_as<T, float>)
                return __builtin_ldexpf(value, exponent);
            else if constexpr (std::same_as<T, double>)
                return __builtin_ldexp(value, exponent);
            else if constexpr (std::same_as<T, long double>)
                return __builtin_ldexpl(value, exponent);
            else
                return std::ldexp(value, exponent);
        }

        // within_tolerance
        // - Test the symmetric maximum of absolute and relative error thresholds
        // - Compare differences and products after exact scaling near the decision boundary
        // - time complexity: O(1)
        // - space complexity: O(1)
        template <std::floating_point T>
        constexpr bool within_tolerance(T a, T b, tolerance<T> tol) noexcept
            pre(tol.absolute >= 0 && std::isfinite(tol.absolute))
            pre(tol.relative >= 0 && std::isfinite(tol.relative))
        {
            if (a == b) return true;
            if (!std::isfinite(a) || !std::isfinite(b)) return false;

            const T x = std::abs(a), y = std::abs(b);
            const T hi = x < y ? y : x, lo = x < y ? x : y;
            const bool opposite = std::signbit(a) != std::signbit(b);
            const T half = hi / 2;
            if (opposite) {
                if (tol.absolute >= hi && tol.absolute - hi >= lo) return true;
                if (tol.relative <= 1) return tol.relative == 1 && lo == 0;
                if (tol.relative >= 2) return true;
            } else {
                if (tol.absolute >= hi) return true;
                if (lo >= half && hi - lo <= tol.absolute) return true;
                if (tol.absolute >= half && hi - tol.absolute <= lo) return true;
                if (tol.relative >= 1) return true;
                if (tol.relative == 0 || (lo < half && tol.relative < T(0.5))) return false;
            }

            int exponent;
            const T scaled_hi = split_exponent(hi, exponent);
            if (!opposite && lo >= half) {
                const T scaled_difference = scale_exponent(T(hi - lo), -exponent);
                return std::fma(-tol.relative, scaled_hi, scaled_difference) <= 0;
            }

            int lo_exponent;
            const T lo_fraction = split_exponent(lo, lo_exponent);
            // When rel differs from 1, the scaled threshold is at least half an epsilon.
            if (lo == 0 || exponent - lo_exponent > std::numeric_limits<T>::digits + 1)
                return opposite;
            const T scaled_lo = scale_exponent(lo_fraction, lo_exponent - exponent);
            if (opposite)
                return std::fma(T(1) - tol.relative, scaled_hi, scaled_lo) <= 0;
            return std::fma(T(1) - tol.relative, scaled_hi, -scaled_lo) <= 0;
        }

        // compare_tolerance
        // - Evaluate operands and thresholds in their common floating-point type.
        template <std::floating_point A, std::floating_point B, std::floating_point T>
        constexpr bool compare_tolerance(A a, B b, tolerance<T> tol) noexcept {
            using F = std::common_type_t<A, B, T>;
            return within_tolerance(F(a), F(b), tolerance<F>{F(tol.absolute), F(tol.relative)});
        }

    } // namespace __numeric

    // almost_equal
    // - For finite values, test |a - b| <= max(absolute, relative * max(|a|, |b|)).
    // - Signed zeros and like-signed infinities compare equal. A NaN compares unequal.
    // - Requires finite, nonnegative tolerances. The comparison is symmetric and can be intransitive.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <std::floating_point A, std::floating_point B, std::floating_point T = std::common_type_t<A, B>>
    constexpr bool almost_equal(A a, B b, tolerance<T> tol = default_tolerance<T>) noexcept {
        return __numeric::compare_tolerance(a, b, tol);
    }

    // almost_zero
    // - Apply almost_equal to x and zero. With relative >= 1 all finite values qualify.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <std::floating_point A, std::floating_point T = A>
    constexpr bool almost_zero(A x, tolerance<T> tol = default_tolerance<T>) noexcept {
        return almost_equal(x, A(0), tol);
    }

    // definitely_less
    // - Return true when a < b and the operands are outside the comparison tolerance.
    // - Intended as a numerical predicate. Its incomparability relation can be intransitive.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <std::floating_point A, std::floating_point B, std::floating_point T = std::common_type_t<A, B>>
    constexpr bool definitely_less(A a, B b, tolerance<T> tol = default_tolerance<T>) noexcept {
        const bool close = almost_equal(a, b, tol);
        return !close && a < b;
    }

    // definitely_greater
    // - Test definitely_less with the operands reversed.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <std::floating_point A, std::floating_point B, std::floating_point T = std::common_type_t<A, B>>
    constexpr bool definitely_greater(A a, B b, tolerance<T> tol = default_tolerance<T>) noexcept {
        return definitely_less(b, a, tol);
    }

} // namespace gold

#endif // __GOLD_BITS_NUMERIC_FP_COMPARISON_HPP
