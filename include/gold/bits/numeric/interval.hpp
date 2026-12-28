// <gold/bits/numeric/interval.hpp> - gold++ library

// Copyright (C) [ 2024 ] - present Desmond Gold

// note: internal header

#pragma once
#ifndef __GOLD_BITS_NUMERIC_INTERVAL_HPP
#define __GOLD_BITS_NUMERIC_INTERVAL_HPP

#include <bit>
#include <cmath>
#include <limits>
#include <gold/basic_types>
#include <gold/bits/concepts/scalar_numeric_type.hpp>
#include <gold/bits/numeric/integer.hpp>
#include <gold/bits/__util/type_identity.hpp>

namespace gold::math {

    namespace __math {

        // interval_cast
        // - Convert a numeric endpoint, rejecting conversions outside the destination range
        // - Floating-to-integer conversion truncates towards zero
        // - time complexity: O(1)
        // - space complexity: O(1)
        template <typename To, typename From>
        constexpr To interval_cast(const From& value) {
            if constexpr (gold::scalar_numeric_type<To> && gold::scalar_numeric_type<From>) {
                if constexpr (std::integral<To> && std::integral<From>) {
                    To result;
                    const bool overflow = __builtin_add_overflow(value, 0, &result);
                    contract_assert(!overflow);
                    return result;
                } else if constexpr (std::integral<To>) {
                    return __numeric::checked_real_to_integer<To>(value);
                } else {
                    const auto max = std::numeric_limits<To>::max();
                    const auto promoted = static_cast<long double>(value);
                    contract_assert(promoted >= -max && promoted <= max);
                }
            }
            return static_cast<To>(value);
        }

        // interval_length
        // - Return the endpoint distance in T, or zero for reversed numeric endpoints
        // - Requires a representable numeric length
        // - time complexity: O(1)
        // - space complexity: O(1)
        template <typename T>
        constexpr T interval_length(const T& first, const T& last) {
            if constexpr (gold::scalar_numeric_type<T>) {
                if (last <= first) return T(0);
                if constexpr (std::integral<T>) {
                    T result;
                    const bool overflow = __builtin_sub_overflow(last, first, &result);
                    contract_assert(!overflow);
                    return result;
                } else {
                    contract_assert(std::isfinite(first) && std::isfinite(last));
                    contract_assert(first >= 0 || last <= std::numeric_limits<T>::max() + first);
                }
            }
            return last - first;
        }

        // endpoint_distance
        // - Compute hi - lo for ordered integral endpoints, including across zero
        template <__numeric::integer_scalar T>
        constexpr std::make_unsigned_t<T> endpoint_distance(T lo, T hi) noexcept
            pre(lo <= hi)
        {
            using U = std::make_unsigned_t<T>;
            return static_cast<U>(static_cast<U>(hi) - static_cast<U>(lo));
        }

        // scale_distance
        // - Compute floor(distance * width / span) with a nonzero span
        // - Decompose overflowing products into whole and fractional contributions
        // - time complexity: O(log width) on the overflow path
        // - space complexity: O(1)
        constexpr gold::uint128_t scale_distance(gold::uint128_t distance, gold::uint128_t width,
                                                 gold::uint128_t span) noexcept
            pre(span != 0)
        {
            using U = gold::uint128_t;
            U product;
            if (!__builtin_mul_overflow(distance, width, &product)) return product / span;

            const U whole = gold::__numeric::checked_multiply(distance / span, width);
            const U part = distance % span;
            U quotient = 0, remainder = 0;
            // Long multiplication with quotient and remainder kept separately.
            for (auto bit = std::bit_width(width); bit > 0; --bit) {
                quotient += quotient;
                if (remainder >= span - remainder) {
                    remainder -= span - remainder;
                    ++quotient;
                } else
                    remainder += remainder;
                if ((width >> (bit - 1)) & 1) {
                    if (remainder >= span - part) {
                        remainder -= span - part;
                        ++quotient;
                    } else
                        remainder += part;
                }
            }
            U result;
            const bool overflow = __builtin_add_overflow(whole, quotient, &result);
            contract_assert(!overflow);
            return result;
        }

        // scaled_span
        // - Represent a positive distance as fraction * 2^exponent without range loss.
        struct scaled_span {
            long double fraction;
            int exponent;
        };

        template <typename T>
        constexpr scaled_span span_parts(T lo, T hi) {
            int exponent;
            if constexpr (std::integral<T>) {
                const auto fraction = __builtin_frexpl(static_cast<long double>(endpoint_distance(lo, hi)), &exponent);
                return {fraction, exponent};
            } else {
                const long double a = lo, b = hi;
                const bool halve = a < 0 && b > std::numeric_limits<long double>::max() + a;
                const auto fraction = __builtin_frexpl(halve ? b / 2 - a / 2 : b - a, &exponent);
                return {fraction, exponent + int(halve)};
            }
        }

        // source_fraction
        // - Divide two distances with the exponent kept separate so even a ratio
        //   outside the floating-point range can be applied to a small or large target.
        template <typename T>
        constexpr scaled_span source_fraction(T value, T first, T last) {
            const auto distance = value < first ? span_parts(value, first) : span_parts(first, value);
            const auto source = span_parts(first, last);
            int exponent;
            const auto fraction = __builtin_frexpl(distance.fraction / source.fraction, &exponent);
            return {fraction, distance.exponent - source.exponent + exponent};
        }

        // scale_binary
        // - Apply a binary fraction to an integral width, truncating the displacement.
        // - For shifts above the native width, accumulate the high word of the product.
        constexpr gold::uint128_t scale_binary(gold::uint128_t width, scaled_span multiplier) {
            using U = gold::uint128_t;
            constexpr auto bits = std::numeric_limits<U>::digits;
            constexpr auto precision = std::numeric_limits<long double>::digits;
            const auto significand = static_cast<U>(__builtin_ldexpl(multiplier.fraction, precision));
            const int shift = precision - multiplier.exponent;
            if (shift <= 0) {
                const U product = __numeric::checked_multiply(width, significand);
                contract_assert(shift > -bits);
                contract_assert(product <= (std::numeric_limits<U>::max() >> -shift));
                return product << -shift;
            }
            if (shift < bits)
                return scale_distance(width, significand, U(1) << shift);
            if (shift >= bits + precision) return 0;

            U high = 0, low = 0, upper = 0;
            for (U mask = significand; mask; mask >>= 1) {
                if (mask & 1) {
                    const U old_low = low;
                    low += width;
                    high += upper + (low < old_low);
                }
                upper = (upper << 1) | (width >> (bits - 1));
                width <<= 1;
            }
            return high >> (shift - bits);
        }

        // apply_fraction
        // - Map a scaled source fraction to real endpoints without forming an
        //   overflowing ratio or product before adding the target origin.
        constexpr long double apply_fraction(long double first, long double last, scaled_span fraction, bool below) {
            constexpr int min_exp = std::numeric_limits<long double>::min_exponent;
            constexpr int max_exp = std::numeric_limits<long double>::max_exponent;
            if (!below && fraction.exponent <= 0 && fraction.exponent >= min_exp)
                return std::lerp(first, last, __builtin_ldexpl(fraction.fraction, fraction.exponent));

            const auto width = span_parts(first, last);
            int product_exp;
            auto product = __builtin_frexpl(width.fraction * fraction.fraction, &product_exp);
            product_exp += width.exponent + fraction.exponent;
            if (below) product = -product;
            contract_assert(product_exp <= max_exp + 1);
            if (product_exp > max_exp)
                return (first / 2 + __builtin_ldexpl(product, product_exp - 1)) * 2;
            return first + __builtin_ldexpl(product, product_exp);
        }

    } // namespace __math


    // note: they are all bound intervals
    // - there is no infinity as an endpoint

    /// math::closed_interval
    // represents closed interval [first, last]
    template <typename T>
    struct closed_interval {
        using value_type = T;

        static constexpr bool first_closed = true;
        static constexpr bool last_closed = true;

        T first;
        T last;

        template <typename U>
        constexpr operator closed_interval<U>() const {
            return closed_interval<U>(__math::interval_cast<U>(first), __math::interval_cast<U>(last));
        }

        constexpr bool includes(const T& op) const noexcept(noexcept(bool(first <= op && op <= last))) {
            return first <= op && op <= last;
        }

        constexpr T length() const {
            return __math::interval_length(first, last);
        }
    };

    /// math::unit_interval
    inline constexpr closed_interval unit_interval (0.0, 1.0);

    /// math::open_interval
    // represents open interval (first, last)
    template <typename T>
    struct open_interval {
        using value_type = T;

        static constexpr bool first_closed = false;
        static constexpr bool last_closed = false;

        T first;
        T last;

        template <typename U>
        constexpr operator open_interval<U>() const {
            return open_interval<U>(__math::interval_cast<U>(first), __math::interval_cast<U>(last));
        }

        constexpr bool includes(const T& op) const noexcept(noexcept(bool(first < op && op < last))) {
            return first < op && op < last;
        }

        constexpr T length() const {
            return __math::interval_length(first, last);
        }
    };

    /// math::left_open_interval
    // represents half left open interval (first, last]
    template <typename T>
    struct left_open_interval {
        using value_type = T;

        static constexpr bool first_closed = false;
        static constexpr bool last_closed = true;

        T first;
        T last;

        template <typename U>
        constexpr operator left_open_interval<U>() const {
            return left_open_interval<U>(__math::interval_cast<U>(first), __math::interval_cast<U>(last));
        }

        constexpr bool includes(const T& op) const noexcept(noexcept(bool(first < op && op <= last))) {
            return first < op && op <= last;
        }

        constexpr T length() const {
            return __math::interval_length(first, last);
        }
    };

    /// math::right_open_interval
    // represents half right open interval [first, last)
    template <typename T>
    struct right_open_interval {
        using value_type = T;

        static constexpr bool first_closed = true;
        static constexpr bool last_closed = false;

        T first;
        T last;

        template <typename U>
        constexpr operator right_open_interval<U>() const {
            return right_open_interval<U>(__math::interval_cast<U>(first), __math::interval_cast<U>(last));
        }

        constexpr bool includes(const T& op) const noexcept(noexcept(bool(first <= op && op < last))) {
            return first <= op && op < last;
        }

        constexpr T length() const {
            return __math::interval_length(first, last);
        }
    };

    namespace __math {

        template <typename From, typename To>
        constexpr bool valid_mapping_inputs(const From& value, const closed_interval<From>& source,
                                            const closed_interval<To>& target) noexcept {
            if constexpr (gold::scalar_numeric_type<From> && gold::scalar_numeric_type<To>)
                return source.first < source.last && target.first <= target.last
                    && std::isfinite(static_cast<long double>(source.first))
                    && std::isfinite(static_cast<long double>(source.last))
                    && std::isfinite(static_cast<long double>(target.first))
                    && std::isfinite(static_cast<long double>(target.last))
                    && std::isfinite(static_cast<long double>(value));
            else
                return true;
        }

    } // namespace __math

    // transmute_value
    // - Map a value between closed intervals, using exact integer arithmetic for integral types
    // - input(s): value, nondegenerate source, nonreversed target with finite numeric endpoints
    // - output(s): mapped value in To, truncating the scaled displacement for integral targets
    // - pre: ordered finite bounds, a nondegenerate source, and a representable result
    // - time complexity: O(1) normally, O(log width) for a wide integer intermediate
    // - space complexity: O(1)
    template <typename From, typename To = From>
    constexpr To transmute_value(__util::non_deduced_t<From> val,
                                 math::closed_interval<From> interval_from,
                                 math::closed_interval<To> interval_to)
        pre(__math::valid_mapping_inputs(val, interval_from, interval_to))
    {
        if constexpr (gold::scalar_numeric_type<From> && gold::scalar_numeric_type<To>) {
            const auto [a, b] = interval_from;
            const auto [c, d] = interval_to;
            if (val == a || c == d) return c;
            if (val == b) return d;
            const bool below = val < a;
            if constexpr (std::integral<To>) {
                const auto width = __math::endpoint_distance(c, d);
                gold::uint128_t offset;
                if constexpr (std::integral<From>) {
                    const auto distance = below ? __math::endpoint_distance(val, a)
                                                : __math::endpoint_distance(a, val);
                    offset = __math::scale_distance(distance, width, __math::endpoint_distance(a, b));
                } else
                    offset = __math::scale_binary(width, __math::source_fraction(val, a, b));

                const auto limit = below ? __math::endpoint_distance(std::numeric_limits<To>::min(), c)
                                         : __math::endpoint_distance(c, std::numeric_limits<To>::max());
                contract_assert(offset <= limit);
                const auto origin = static_cast<gold::uint128_t>(c);
                return static_cast<To>(below ? origin - offset : origin + offset);
            } else {
                const auto fraction = __math::source_fraction(val, a, b);
                return __math::interval_cast<To>(__math::apply_fraction(c, d, fraction, below));
            }
        } else {
            const math::closed_interval<To> source = interval_from;
            return (static_cast<To>(val) - source.first) * interval_to.length() / source.length() + interval_to.first;
        }
    }

    // normalize_value
    // - Express a value in units of a nondegenerate source interval
    // - output(s): value mapped to the unit interval in To
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <typename To = double, typename From>
    constexpr To normalize_value(__util::non_deduced_t<From> val,
                                 math::closed_interval<From> interval_from) {
        return transmute_value(val, interval_from, static_cast<math::closed_interval<To>>(math::unit_interval));
    }

} // namespace gold::math

#endif // __GOLD_BITS_NUMERIC_INTERVAL_HPP
