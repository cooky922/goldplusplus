// <gold/bits/numeric/integer.hpp> - gold++ library
//
// Copyright (C) [ 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_NUMERIC_INTEGER_HPP
#define __GOLD_BITS_NUMERIC_INTEGER_HPP

#include <concepts>
#include <limits>
#include <type_traits>
#include <gold/bits/concepts/scalar_numeric_type.hpp>

namespace gold::__numeric {

    template <typename T>
    concept integer_scalar = std::integral<T> && gold::scalar_numeric_type<std::remove_cv_t<T>>;

    template <typename T>
    concept signed_integer_scalar = integer_scalar<T> && std::signed_integral<T>;

    template <typename T>
    concept unsigned_integer_scalar = integer_scalar<T> && std::unsigned_integral<T>;

    // unsigned_magnitude
    // - Return the magnitude in the corresponding unsigned type, including for signed minima
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <integer_scalar T>
    constexpr std::make_unsigned_t<T> unsigned_magnitude(T value) noexcept {
        using U = std::make_unsigned_t<T>;
        const U bits = static_cast<U>(value);
        if constexpr (std::is_signed_v<T>)
            if (value < 0) return static_cast<U>(U(0) - bits);
        return bits;
    }

    // checked_real_to_integer
    // - Truncate towards zero, asserting that the integral value fits in T.
    template <integer_scalar T, std::floating_point F>
    constexpr T checked_real_to_integer(F value) noexcept {
        const long double integral = __builtin_truncl(static_cast<long double>(value));
        const long double upper = __builtin_ldexpl(1.L, std::numeric_limits<T>::digits);
        const long double lower = std::is_signed_v<T> ? -upper : 0.L;
        contract_assert(integral >= lower && integral < upper);
        return static_cast<T>(integral);
    }

    // checked_multiply
    // - Multiply in mathematical precision, asserting that the result fits in T
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <integer_scalar T>
    constexpr T checked_multiply(T a, T b) noexcept {
        T result;
        const bool overflow = __builtin_mul_overflow(a, b, &result);
        contract_assert(!overflow);
        return result;
    }

} // namespace gold::__numeric

#endif // __GOLD_BITS_NUMERIC_INTEGER_HPP
