// <gold/bits/numeric/angle.hpp> - gold++ library

// Copyright (C) [ 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_NUMERIC_ANGLE_HPP
#define __GOLD_BITS_NUMERIC_ANGLE_HPP

#include <concepts>
#include <numbers>
#include <type_traits>
#include <gold/bits/concepts/scalar_numeric_type.hpp>
#include <gold/bits/numeric/numbers.hpp>

namespace gold::math {

    namespace __math {

        template <typename T>
        using angle_real_t = std::conditional_t<std::integral<T>, double, T>;

    } // namespace __math

    // Scalar angle conversions use a single multiplication or division by a
    // positive factor. Integral inputs produce double and real inputs retain
    // their type. Signed zero is preserved. Time and space are constant.

    // to_radians
    // - Convert degrees to radians.
    template <gold::scalar_numeric_type T>
    constexpr auto to_radians(T degrees) noexcept {
        using F = __math::angle_real_t<T>;
        return F(degrees) * (std::numbers::pi_v<F> / F(180));
    }

    // to_degrees
    // - Convert radians to degrees.
    template <gold::scalar_numeric_type T>
    constexpr auto to_degrees(T radians) noexcept {
        using F = __math::angle_real_t<T>;
        return F(radians) * (F(180) / std::numbers::pi_v<F>);
    }

    // turns_to_radians
    // - Convert turns to radians.
    template <gold::scalar_numeric_type T>
    constexpr auto turns_to_radians(T turns) noexcept {
        using F = __math::angle_real_t<T>;
        return F(turns) * numbers::tau_v<F>;
    }

    // radians_to_turns
    // - Convert radians to turns.
    template <gold::scalar_numeric_type T>
    constexpr auto radians_to_turns(T radians) noexcept {
        using F = __math::angle_real_t<T>;
        return F(radians) / numbers::tau_v<F>;
    }

    // degrees_to_turns
    // - Convert degrees to turns.
    template <gold::scalar_numeric_type T>
    constexpr auto degrees_to_turns(T degrees) noexcept {
        using F = __math::angle_real_t<T>;
        return F(degrees) / F(360);
    }

    // turns_to_degrees
    // - Convert turns to degrees.
    template <gold::scalar_numeric_type T>
    constexpr auto turns_to_degrees(T turns) noexcept {
        using F = __math::angle_real_t<T>;
        return F(turns) * F(360);
    }

} // namespace gold::math

#endif // __GOLD_BITS_NUMERIC_ANGLE_HPP
