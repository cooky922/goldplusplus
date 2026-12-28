// <gold/bits/numeric/round_multiple.hpp> - gold++ library

// Copyright (C) [ 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_NUMERIC_ROUND_MULTIPLE_HPP
#define __GOLD_BITS_NUMERIC_ROUND_MULTIPLE_HPP

#include <gold/bits/numeric/integer_division.hpp>

namespace gold {

    namespace __numeric {

        // rounded_multiple
        // - Apply a division rounding mode to the unsigned magnitudes and restore the sign
        // - Check the result directly in T, including when the multiple is the signed minimum
        // - time complexity: O(1)
        // - space complexity: O(1)
        template <division_mode Mode, integer_scalar T>
        constexpr T rounded_multiple(T x, T multiple) noexcept
            pre(multiple != 0)
        {
            const auto value = unsigned_magnitude(x);
            const auto step = unsigned_magnitude(multiple);
            using U = decltype(unsigned_magnitude(x));
            U quotient;
            if constexpr (Mode == division_mode::tie_away)
                quotient = div_ties_away_zero(value, step);
            else if constexpr (Mode == division_mode::negative)
                quotient = x < 0 ? div_away_zero(value, step) : div_to_zero(value, step);
            else
                quotient = x < 0 ? div_to_zero(value, step) : div_away_zero(value, step);

            const U magnitude = checked_multiply(quotient, step);
            T result;
            const bool overflow = x < 0 ? __builtin_sub_overflow(0, magnitude, &result)
                                        : __builtin_add_overflow(0, magnitude, &result);
            contract_assert(!overflow);
            return result;
        }

    } // namespace __numeric

    // Rounding to multiples is a gold++ extension. The sign of the multiple has
    // no effect. The multiple must be nonzero and the result must fit in T.
    // All three operations take constant time and space.

    // floor_to_multiple
    // - Return the greatest multiple less than or equal to x.
    template <__numeric::integer_scalar T>
    constexpr T floor_to_multiple(T x, T multiple) noexcept {
        return __numeric::rounded_multiple<__numeric::division_mode::negative>(x, multiple);
    }

    // ceil_to_multiple
    // - Return the least multiple greater than or equal to x.
    template <__numeric::integer_scalar T>
    constexpr T ceil_to_multiple(T x, T multiple) noexcept {
        return __numeric::rounded_multiple<__numeric::division_mode::positive>(x, multiple);
    }

    // round_to_multiple
    // - Return the nearest multiple, breaking halfway ties away from zero.
    template <__numeric::integer_scalar T>
    constexpr T round_to_multiple(T x, T multiple) noexcept {
        return __numeric::rounded_multiple<__numeric::division_mode::tie_away>(x, multiple);
    }

} // namespace gold

#endif // __GOLD_BITS_NUMERIC_ROUND_MULTIPLE_HPP
