// <gold/bits/numeric/math_ranges.hpp> - gold++ library

// Copyright (C) [ 2025 - 2026 ] - present Desmond Gold

// note: internal header
#pragma once
#ifndef __GOLD_BITS_NUMERIC_MATH_RANGES_HPP
#define __GOLD_BITS_NUMERIC_MATH_RANGES_HPP

#include <type_traits>
#include <bits/ranges_base.h>
#include <gold/bits/concepts/scalar_numeric_type.hpp>
#include <gold/bits/numeric/integer.hpp>

namespace gold::math {

    namespace __math {

        template <typename R>
        concept scalar_numeric_range = std::ranges::input_range<R>
            && gold::scalar_numeric_type<std::ranges::range_value_t<R>>;

        template <typename T>
        concept accumulator_type = std::same_as<T, void>
            || (gold::scalar_numeric_type<T> && std::same_as<T, std::remove_cv_t<T>>);

        template <typename T, typename... U>
        using accumulator_t = std::conditional_t<std::same_as<T, void>, std::common_type_t<U...>, T>;

        // accumulator_cast
        // - Convert an element before arithmetic, checking real-to-integer narrowing.
        template <typename T, typename V>
        constexpr T accumulator_cast(V value) noexcept {
            if constexpr (std::integral<T> && std::floating_point<V>)
                return __numeric::checked_real_to_integer<T>(value);
            else
                return static_cast<T>(value);
        }

        // accumulate_add and accumulate_multiply
        // - Keep every operation in the selected accumulator type
        // - Signed intermediates must be representable. Unsigned arithmetic is modular.
        // - time complexity: O(1)
        // - space complexity: O(1)
        template <typename T>
        constexpr T accumulate_add(T a, T b) {
            if constexpr (std::integral<T>) {
                T result;
                const bool overflow = __builtin_add_overflow(a, b, &result);
                if constexpr (std::is_signed_v<T>)
                    contract_assert(!overflow);
                return result;
            } else
                return a + b;
        }

        template <typename T>
        constexpr T accumulate_multiply(T a, T b) {
            if constexpr (std::signed_integral<T>)
                return __numeric::checked_multiply(a, b);
            else if constexpr (std::unsigned_integral<T>) {
                T result;
                __builtin_mul_overflow(a, b, &result);
                return result;
            } else
                return a * b;
        }

    } // namespace __math

    // sum
    // - Add a numeric input range in order, starting at zero
    // - output(s): explicit accumulator type T or the range value type
    // - pre: floating values converted to integral accumulators must fit after truncation
    // - pre: every signed arithmetic intermediate is representable
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <__math::accumulator_type T = void, __math::scalar_numeric_range R>
    constexpr auto sum(R&& r) {
        using A = __math::accumulator_t<T, std::ranges::range_value_t<R>>;
        A result = 0;
        for (auto&& elem : r)
            result = __math::accumulate_add(result, __math::accumulator_cast<A>(static_cast<std::ranges::range_value_t<R>>(elem)));
        return result;
    }

    // product
    // - Multiply a numeric input range in order, starting at one
    // - output(s): explicit accumulator type T or the range value type
    // - pre: floating values converted to integral accumulators must fit after truncation
    // - pre: every signed arithmetic intermediate is representable
    // - post: evaluates every element, preserving floating-point signed zero and nonfinite behavior
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <__math::accumulator_type T = void, __math::scalar_numeric_range R>
    constexpr auto product(R&& r) {
        using A = __math::accumulator_t<T, std::ranges::range_value_t<R>>;
        A result = 1;
        for (auto&& elem : r)
            result = __math::accumulate_multiply(result, __math::accumulator_cast<A>(static_cast<std::ranges::range_value_t<R>>(elem)));
        return result;
    }

    // inner_product
    // - Sum pairwise products after converting both operands to the accumulator type
    // - output(s): explicit accumulator type T or the common range value type
    // - pre: floating values converted to integral accumulators must fit after truncation
    // - pre: equal range lengths and representable signed arithmetic intermediates
    // - time complexity: O(min(n, m))
    // - space complexity: O(1)
    template <__math::accumulator_type T = void, __math::scalar_numeric_range R1, __math::scalar_numeric_range R2>
    constexpr auto inner_product(R1&& r1, R2&& r2) {
        using V1 = std::ranges::range_value_t<R1>;
        using V2 = std::ranges::range_value_t<R2>;
        using A = __math::accumulator_t<T, V1, V2>;
        A result = 0;
        if constexpr (std::ranges::sized_range<R1> && std::ranges::sized_range<R2>) {
            const bool equal_size = std::ranges::size(r1) == std::ranges::size(r2);
            contract_assert(equal_size);
        }
        auto iter1 = std::ranges::begin(r1);
        const auto sent1 = std::ranges::end(r1);
        auto iter2 = std::ranges::begin(r2);
        const auto sent2 = std::ranges::end(r2);
        while (iter1 != sent1 && iter2 != sent2) {
            const auto term = __math::accumulate_multiply(__math::accumulator_cast<A>(static_cast<V1>(*iter1)),
                                                         __math::accumulator_cast<A>(static_cast<V2>(*iter2)));
            result = __math::accumulate_add(result, term);
            ++iter1;
            ++iter2;
        }
        contract_assert(iter1 == sent1 && iter2 == sent2);
        return result;
    }

    // Retain calls that explicitly supplied a range type before the accumulator.
    template <__math::scalar_numeric_range R, __math::accumulator_type T = void>
    constexpr auto sum(std::type_identity_t<R>&& r) {
        return math::sum<T>(static_cast<R&&>(r));
    }

    template <__math::scalar_numeric_range R, __math::accumulator_type T = void>
    constexpr auto product(std::type_identity_t<R>&& r) {
        return math::product<T>(static_cast<R&&>(r));
    }

    template <__math::scalar_numeric_range R1, __math::scalar_numeric_range R2, __math::accumulator_type T = void>
    constexpr auto inner_product(std::type_identity_t<R1>&& r1, R2&& r2) {
        return math::inner_product<T>(static_cast<R1&&>(r1), static_cast<R2&&>(r2));
    }

} // namespace gold::math

#endif // __GOLD_BITS_NUMERIC_MATH_RANGES_HPP
