// <gold/bits/numeric/integer_division.hpp> - gold++ library

// Copyright (C) [ 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_NUMERIC_INTEGER_DIVISION_HPP
#define __GOLD_BITS_NUMERIC_INTEGER_DIVISION_HPP

#include <compare>
#include <limits>
#include <gold/bits/numeric/integer.hpp>

namespace gold {

    // div_result
    // - Aggregate holding the quotient and remainder in the operand type
    // - Unsigned remainders encode negative values modulo 2 to the width of T
    template <typename T>
    struct div_result {
        T quotient;
        T remainder;

        friend constexpr auto operator<=>(const div_result&, const div_result&) = default;
    };

    namespace __numeric {

        enum class division_mode {
            zero, away, positive, negative, euclid,
            tie_zero, tie_away, tie_positive, tie_negative, tie_even, tie_odd
        };

        // divide
        // - Derive a rounded quotient and remainder from one truncating division
        // - Requires a nonzero divisor and a representable quotient
        // - time complexity: O(1)
        // - space complexity: O(1)
        template <division_mode Mode, integer_scalar T>
        constexpr div_result<T> divide(T x, T y) noexcept
            pre(y != 0)
            pre(!std::is_signed_v<T> || y != T(-1) || x != std::numeric_limits<T>::min())
        {

            const T q = x / y;
            const T r = x % y;
            if constexpr (Mode == division_mode::zero)
                return {q, r};
            if (r == 0) return {q, r};

            const bool negative = (x < 0) != (y < 0);
            bool adjust;
            if constexpr (Mode == division_mode::away)
                adjust = true;
            else if constexpr (Mode == division_mode::positive)
                adjust = !negative;
            else if constexpr (Mode == division_mode::negative)
                adjust = negative;
            else if constexpr (Mode == division_mode::euclid)
                adjust = r < 0;
            else {
                const auto distance = unsigned_magnitude(r);
                const auto complement = unsigned_magnitude(y) - distance;
                bool adjust_tie = false;
                if constexpr (Mode == division_mode::tie_away) adjust_tie = true;
                if constexpr (Mode == division_mode::tie_positive) adjust_tie = !negative;
                if constexpr (Mode == division_mode::tie_negative) adjust_tie = negative;
                if constexpr (Mode == division_mode::tie_even) adjust_tie = q % 2 != 0;
                if constexpr (Mode == division_mode::tie_odd) adjust_tie = q % 2 == 0;
                adjust = distance > complement || (adjust_tie && distance == complement);
            }

            if (!adjust) return {q, r};
            // Add or subtract y directly to avoid negating the minimum signed divisor.
            if (negative)
                return {T(q - 1), T(r + y)};
            return {T(q + 1), T(r - y)};
        }

    } // namespace __numeric

    // Division API follows P3724R4, including same-type deduction and the explicit
    // directional names. Every operation uses constant time and space.
    // A nonzero divisor and a quotient representable in T are required.

    // div_to_zero
    // - Return x / y rounded towards zero.
    template <__numeric::integer_scalar T>
    constexpr T div_to_zero(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::zero>(x, y).quotient;
    }

    // div_rem_to_zero
    // - Return div_to_zero(x, y) and the remainder in T.
    template <__numeric::integer_scalar T>
    constexpr div_result<T> div_rem_to_zero(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::zero>(x, y);
    }

    // div_away_zero
    // - Return x / y rounded away from zero.
    template <__numeric::integer_scalar T>
    constexpr T div_away_zero(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::away>(x, y).quotient;
    }

    // div_rem_away_zero
    // - Return div_away_zero(x, y) and the remainder in T.
    template <__numeric::integer_scalar T>
    constexpr div_result<T> div_rem_away_zero(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::away>(x, y);
    }

    // div_to_pos_inf
    // - Return x / y rounded towards positive infinity.
    template <__numeric::integer_scalar T>
    constexpr T div_to_pos_inf(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::positive>(x, y).quotient;
    }

    // div_rem_to_pos_inf
    // - Return div_to_pos_inf(x, y) and the remainder in T.
    template <__numeric::integer_scalar T>
    constexpr div_result<T> div_rem_to_pos_inf(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::positive>(x, y);
    }

    // div_to_neg_inf
    // - Return x / y rounded towards negative infinity.
    template <__numeric::integer_scalar T>
    constexpr T div_to_neg_inf(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::negative>(x, y).quotient;
    }

    // div_rem_to_neg_inf
    // - Return div_to_neg_inf(x, y) and the remainder in T.
    template <__numeric::integer_scalar T>
    constexpr div_result<T> div_rem_to_neg_inf(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::negative>(x, y);
    }

    // div_euclid
    // - Return x / y chosen to give a nonnegative remainder.
    template <__numeric::integer_scalar T>
    constexpr T div_euclid(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::euclid>(x, y).quotient;
    }

    // div_rem_euclid
    // - Return div_euclid(x, y) and the remainder in T.
    template <__numeric::integer_scalar T>
    constexpr div_result<T> div_rem_euclid(T x, const T y) noexcept
        post(result: result.remainder >= 0 && __numeric::unsigned_magnitude(result.remainder) < __numeric::unsigned_magnitude(y))
    {
        return __numeric::divide<__numeric::division_mode::euclid>(x, y);
    }

    // div_ties_to_zero
    // - Return x / y rounded to the nearest integer with ties towards zero.
    template <__numeric::integer_scalar T>
    constexpr T div_ties_to_zero(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_zero>(x, y).quotient;
    }

    // div_rem_ties_to_zero
    // - Return div_ties_to_zero(x, y) and the remainder in T.
    template <__numeric::integer_scalar T>
    constexpr div_result<T> div_rem_ties_to_zero(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_zero>(x, y);
    }

    // div_ties_away_zero
    // - Return x / y rounded to the nearest integer with ties away from zero.
    template <__numeric::integer_scalar T>
    constexpr T div_ties_away_zero(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_away>(x, y).quotient;
    }

    // div_rem_ties_away_zero
    // - Return div_ties_away_zero(x, y) and the remainder in T.
    template <__numeric::integer_scalar T>
    constexpr div_result<T> div_rem_ties_away_zero(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_away>(x, y);
    }

    // div_ties_to_pos_inf
    // - Return x / y rounded to the nearest integer with ties towards positive infinity.
    template <__numeric::integer_scalar T>
    constexpr T div_ties_to_pos_inf(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_positive>(x, y).quotient;
    }

    // div_rem_ties_to_pos_inf
    // - Return div_ties_to_pos_inf(x, y) and the remainder in T.
    template <__numeric::integer_scalar T>
    constexpr div_result<T> div_rem_ties_to_pos_inf(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_positive>(x, y);
    }

    // div_ties_to_neg_inf
    // - Return x / y rounded to the nearest integer with ties towards negative infinity.
    template <__numeric::integer_scalar T>
    constexpr T div_ties_to_neg_inf(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_negative>(x, y).quotient;
    }

    // div_rem_ties_to_neg_inf
    // - Return div_ties_to_neg_inf(x, y) and the remainder in T.
    template <__numeric::integer_scalar T>
    constexpr div_result<T> div_rem_ties_to_neg_inf(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_negative>(x, y);
    }

    // div_ties_to_even
    // - Return x / y rounded to the nearest integer with ties to even.
    template <__numeric::integer_scalar T>
    constexpr T div_ties_to_even(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_even>(x, y).quotient;
    }

    // div_rem_ties_to_even
    // - Return div_ties_to_even(x, y) and the remainder in T.
    template <__numeric::integer_scalar T>
    constexpr div_result<T> div_rem_ties_to_even(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_even>(x, y);
    }

    // div_ties_to_odd
    // - Return x / y rounded to the nearest integer with ties to odd.
    template <__numeric::integer_scalar T>
    constexpr T div_ties_to_odd(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_odd>(x, y).quotient;
    }

    // div_rem_ties_to_odd
    // - Return div_ties_to_odd(x, y) and the remainder in T.
    template <__numeric::integer_scalar T>
    constexpr div_result<T> div_rem_ties_to_odd(T x, T y) noexcept {
        return __numeric::divide<__numeric::division_mode::tie_odd>(x, y);
    }

    // rem_euclid
    // - Return the Euclidean remainder in [0, |y|) under the division contract above.
    template <__numeric::integer_scalar T>
    constexpr T rem_euclid(T x, T y) noexcept {
        return div_rem_euclid(x, y).remainder;
    }

} // namespace gold

#endif // __GOLD_BITS_NUMERIC_INTEGER_DIVISION_HPP
