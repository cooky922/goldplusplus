// <gold/bits/numeric/interval_ops.hpp> - gold++ library

// Copyright (C) [ 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_NUMERIC_INTERVAL_OPS_HPP
#define __GOLD_BITS_NUMERIC_INTERVAL_OPS_HPP

#include <cmath>
#include <compare>
#include <concepts>
#include <limits>
#include <numeric>
#include <type_traits>
#include <gold/basic_types>
#include <gold/bits/concepts/scalar_numeric_type.hpp>
#include <gold/bits/numeric/interval.hpp>

namespace gold::math {

    // interval
    // - Bounded interval result with inclusivity determined at runtime
    // - Equal endpoints are a singleton only if both are closed
    // - Default construction gives an empty interval
    template <gold::scalar_numeric_type T>
    struct interval {
        using value_type = T;

        T first{};
        T last{};
        bool first_closed{};
        bool last_closed{};
    };

    namespace __math {

        template <typename I, typename T = typename I::value_type>
        concept numeric_interval = gold::scalar_numeric_type<T>
            && (std::same_as<I, closed_interval<T>> || std::same_as<I, open_interval<T>>
                || std::same_as<I, left_open_interval<T>> || std::same_as<I, right_open_interval<T>>
                || std::same_as<I, interval<T>>);

        // endpoint_order
        // - Compare mixed endpoints without rounding an integer to floating point or
        //   converting a negative integer to unsigned before comparing signs.
        // - time complexity: O(1)
        // - space complexity: O(1)
        template <gold::scalar_numeric_type A, gold::scalar_numeric_type B>
        constexpr std::partial_ordering endpoint_order(A a, B b) noexcept {
            using O = std::partial_ordering;
            if constexpr (std::integral<A> && std::floating_point<B>) {
                if (std::isnan(b)) return O::unordered;
                const long double bound = std::ldexp(1.L, std::numeric_limits<A>::digits);
                const long double low = std::is_signed_v<A> ? -bound : 0.L;
                const long double real = b;
                if (real >= bound) return O::less;
                if (real < low) return O::greater;
                const auto whole = static_cast<A>(real);
                if (a != whole) return a <=> whole;
                const auto truncated = std::trunc(real);
                return truncated <=> real;
            } else if constexpr (std::floating_point<A> && std::integral<B>) {
                const auto order = endpoint_order(b, a);
                if (order < 0) return O::greater;
                if (order > 0) return O::less;
                return order;
            } else if constexpr (std::integral<A> && std::integral<B> && (std::is_signed_v<A> != std::is_signed_v<B>)) {
                if constexpr (std::is_signed_v<A>) {
                    if (a < 0) return O::less;
                } else {
                    if (b < 0) return O::greater;
                }
                return static_cast<gold::uint128_t>(a) <=> static_cast<gold::uint128_t>(b);
            } else
                return a <=> b;
        }

        // interval_common_type
        // - Use a widened signed integer for mixed signs and widen real results
        //   to long double when the ordinary common type lacks integer precision.
        template <typename A, typename B>
        constexpr auto interval_common_type() {
            using C = std::common_type_t<A, B>;
            if constexpr (std::integral<A> && std::integral<B> && (std::is_signed_v<A> != std::is_signed_v<B>)) {
                using U = std::conditional_t<std::is_signed_v<A>, B, A>;
                using S = std::conditional_t<std::is_signed_v<A>, A, B>;
                if constexpr (std::numeric_limits<S>::digits >= std::numeric_limits<U>::digits)
                    return std::type_identity<S>{};
                else if constexpr (std::numeric_limits<U>::digits < std::numeric_limits<gold::int64_t>::digits)
                    return std::type_identity<gold::int64_t>{};
                else
                    return std::type_identity<gold::int128_t>{};
            } else if constexpr (std::integral<A> != std::integral<B>) {
                using I = std::conditional_t<std::integral<A>, A, B>;
                if constexpr (std::numeric_limits<C>::digits < std::numeric_limits<I>::digits)
                    return std::type_identity<std::common_type_t<C, long double>>{};
                else
                    return std::type_identity<C>{};
            } else
                return std::type_identity<C>{};
        }

        template <typename A, typename B>
        using interval_common_t = typename decltype(interval_common_type<A, B>())::type;

        // exact_endpoint
        // - Reject selected mixed endpoints that the result type cannot represent exactly.
        template <typename R, typename T>
        constexpr R exact_endpoint(T value) {
            if constexpr (std::same_as<R, T>)
                return value;
            else {
                const R endpoint = interval_cast<R>(value);
                contract_assert(endpoint_order(endpoint, value) == 0);
                return endpoint;
            }
        }

    } // namespace __math

    // is_empty
    // - Test reversed endpoints, excluded degenerate endpoints, and nonfinite bounds.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <__math::numeric_interval I>
    constexpr bool is_empty(const I& i) noexcept {
        if constexpr (std::floating_point<typename I::value_type>)
            if (!std::isfinite(i.first) || !std::isfinite(i.last)) return true;
        return i.first > i.last || (i.first == i.last && !(i.first_closed && i.last_closed));
    }

    // is_singleton
    // - Test a nonempty interval with coincident endpoints.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <__math::numeric_interval I>
    constexpr bool is_singleton(const I& i) noexcept {
        return !is_empty(i) && i.first == i.last;
    }

    // contains
    // - Test membership of a value, including the selected endpoint policies.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <__math::numeric_interval I, gold::scalar_numeric_type T>
    constexpr bool contains(const I& i, T value) noexcept {
        if (is_empty(i)) return false;
        if constexpr (std::same_as<T, typename I::value_type> && requires { i.includes(value); })
            return i.includes(value);
        else {
            const auto left = __math::endpoint_order(i.first, value);
            const auto right = __math::endpoint_order(value, i.last);
            return (left < 0 || (left == 0 && i.first_closed))
                && (right < 0 || (right == 0 && i.last_closed));
        }
    }

    // contains
    // - Test whether every point of inner belongs to outer. An empty input is a subset.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <__math::numeric_interval O, __math::numeric_interval I>
    constexpr bool contains(const O& outer, const I& inner) noexcept {
        if (is_empty(inner)) return true;
        if (is_empty(outer)) return false;
        const auto left = __math::endpoint_order(outer.first, inner.first);
        const auto right = __math::endpoint_order(inner.last, outer.last);
        return (left < 0 || (left == 0 && (outer.first_closed || !inner.first_closed)))
            && (right < 0 || (right == 0 && (outer.last_closed || !inner.last_closed)));
    }

    // overlaps
    // - Test whether the intersection contains at least one point.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <__math::numeric_interval A, __math::numeric_interval B>
    constexpr bool overlaps(const A& a, const B& b) noexcept {
        if (is_empty(a) || is_empty(b)) return false;
        const auto left = __math::endpoint_order(a.first, b.last);
        const auto right = __math::endpoint_order(b.first, a.last);
        return (left < 0 || (left == 0 && a.first_closed && b.last_closed))
            && (right < 0 || (right == 0 && b.first_closed && a.last_closed));
    }

    // disjoint
    // - Test whether the intervals share no points.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <__math::numeric_interval A, __math::numeric_interval B>
    constexpr bool disjoint(const A& a, const B& b) noexcept {
        return !overlaps(a, b);
    }

    // intersection
    // - Return the common points in an interval with runtime endpoint policies.
    // - Selected endpoints must be representable in the result type.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <__math::numeric_interval A, __math::numeric_interval B>
    constexpr auto intersection(const A& a, const B& b) {
        using R = __math::interval_common_t<typename A::value_type, typename B::value_type>;
        if (!overlaps(a, b)) return interval<R>{};
        const auto left = __math::endpoint_order(a.first, b.first);
        const auto right = __math::endpoint_order(a.last, b.last);
        return interval<R>{
            left < 0 ? __math::exact_endpoint<R>(b.first) : __math::exact_endpoint<R>(a.first),
            right > 0 ? __math::exact_endpoint<R>(b.last) : __math::exact_endpoint<R>(a.last),
            left == 0 ? a.first_closed && b.first_closed : left < 0 ? b.first_closed : a.first_closed,
            right == 0 ? a.last_closed && b.last_closed : right > 0 ? b.last_closed : a.last_closed
        };
    }

    // hull
    // - Return the smallest interval containing both inputs, including any gap.
    // - Selected endpoints must be representable in the result type.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <__math::numeric_interval A, __math::numeric_interval B>
    constexpr auto hull(const A& a, const B& b) {
        using R = __math::interval_common_t<typename A::value_type, typename B::value_type>;
        if (is_empty(a)) {
            if (is_empty(b)) return interval<R>{};
            return interval<R>{__math::exact_endpoint<R>(b.first), __math::exact_endpoint<R>(b.last),
                               b.first_closed, b.last_closed};
        }
        if (is_empty(b))
            return interval<R>{__math::exact_endpoint<R>(a.first), __math::exact_endpoint<R>(a.last),
                               a.first_closed, a.last_closed};
        const auto left = __math::endpoint_order(a.first, b.first);
        const auto right = __math::endpoint_order(a.last, b.last);
        return interval<R>{
            left > 0 ? __math::exact_endpoint<R>(b.first) : __math::exact_endpoint<R>(a.first),
            right < 0 ? __math::exact_endpoint<R>(b.last) : __math::exact_endpoint<R>(a.last),
            left == 0 ? a.first_closed || b.first_closed : left > 0 ? b.first_closed : a.first_closed,
            right == 0 ? a.last_closed || b.last_closed : right < 0 ? b.last_closed : a.last_closed
        };
    }

    // midpoint
    // - Return the midpoint of the bounds, rounded down for integral endpoints.
    // - Requires a nonempty interval.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <__math::numeric_interval I>
    constexpr auto midpoint(const I& i) noexcept
        pre(!is_empty(i))
    {
        return std::midpoint(i.first, i.last);
    }

    // clamp
    // - Return the value or nearest bound of a nonempty closed interval.
    // - Requires nonempty bounds and an ordered value.
    // - The selected value or bound must be representable in the result type.
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <gold::scalar_numeric_type T, gold::scalar_numeric_type B>
    constexpr auto clamp(T value, const closed_interval<B>& bounds) noexcept
        pre(!is_empty(bounds))
        pre(!std::isnan(static_cast<long double>(value)))
    {
        using R = __math::interval_common_t<T, B>;
        const auto lower = __math::endpoint_order(value, bounds.first);
        if (lower < 0) return __math::exact_endpoint<R>(bounds.first);
        if (__math::endpoint_order(value, bounds.last) > 0)
            return __math::exact_endpoint<R>(bounds.last);
        return __math::exact_endpoint<R>(value);
    }

    // wrap
    // - Return the periodic representative in [first, last), regardless of bound policies.
    // - Requires finite endpoints with first < last and a finite value of the endpoint type.
    // - time complexity: O(1) in the scalar type
    // - space complexity: O(1)
    template <gold::scalar_numeric_type T, __math::numeric_interval I>
        requires std::same_as<T, typename I::value_type>
    constexpr T wrap(T value, const I& bounds) noexcept
        pre(bounds.first < bounds.last && !is_empty(bounds))
        pre(std::isfinite(static_cast<long double>(value)))
        post(result: result >= bounds.first && result < bounds.last)
    {
        const T first = bounds.first, last = bounds.last;
        if constexpr (std::integral<T>) {
            const auto width = __math::endpoint_distance(first, last);
            const bool below = value < first;
            const auto distance = below ? __math::endpoint_distance(value, first)
                                        : __math::endpoint_distance(first, value);
            auto offset = distance % width;
            if (below && offset != 0) offset = width - offset;
            return static_cast<T>(static_cast<gold::uint128_t>(first) + offset);
        } else {
            if (first <= value && value < last) return value;
            if (value == last) return first;

            using F = std::common_type_t<T, long double>;
            const F a = first, b = last, x = value;
            const F max = std::numeric_limits<F>::max();
            F result;
            if (a < 0 && b > max + a) {
                // The floating-point domain cannot span two periods of this width.
                result = x < a ? b - (a - x) : a + (x - b);
            } else {
                const F width = b - a;
                F offset;
                if ((a < 0 && x > max + a) || (a > 0 && x < a - max)) {
                    const F value_rem = std::fmod(x, width);
                    const F first_rem = std::fmod(a, width);
                    if (value_rem >= 0 && first_rem < 0)
                        offset = value_rem - (width + first_rem);
                    else if (value_rem < 0 && first_rem >= 0)
                        offset = (width + value_rem) - first_rem;
                    else
                        offset = value_rem - first_rem;
                } else
                    offset = std::fmod(x - a, width);
                result = offset < 0 ? b + offset : a + offset;
            }
            const T rounded = static_cast<T>(result);
            if (rounded >= last) return std::nextafter(last, first);
            return rounded < first ? first : rounded;
        }
    }

} // namespace gold::math

#endif // __GOLD_BITS_NUMERIC_INTERVAL_OPS_HPP
