// <gold/bits/canvas/geometry.hpp> - gold++ library

// Copyright (C) [ 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_CANVAS_METRICS_HPP

#include <compare>
#include <gold/basic_types>
#include <gold/bits/algo/min_max.hpp>

namespace gold::inline preview::canvas {

    namespace __canvas {

        /// __canvas::scalar_numeric_type
        template <typename T>
        concept scalar_numeric_type =
            std::is_arithmetic_v<T> && !std::is_same_v<T, bool> &&
            std::is_same_v<T, std::remove_cv_t<T>>;

    } // namespace __canvas

    //// Forward Declarations
    /// canvas::basic_point [fwd]
    // it represents a location in a coordinate system
    template <__canvas::scalar_numeric_type T>
    struct basic_point;

    /// canvas::basic_offset [fwd]
    // it represents a relative displacement between two locations
    template <__canvas::scalar_numeric_type T>
    struct basic_offset;

    /// canvas::basic_extent [fwd];
    // it represents dimensions of a 2D object without a location
    template <__canvas::scalar_numeric_type T>
    struct basic_extent;

    /// canvas::basic_rect [fwd]
    // it represents a rectangular area described by its origin and extent
    // it constitutes half-open area
    // = [origin.x, origin.x + extent.width) x [origin.y, origin.y + extent.height)
    template <__canvas::scalar_numeric_type T>
    struct basic_rect;

    /// canvas::basic_insets [fwd]
    // it represents distances applied inward or outward from
    // each edge of a rectangular area
    template <__canvas::scalar_numeric_type T>
    struct basic_insets;

    // ............................

    /// canvas::basic_point
    template <__canvas::scalar_numeric_type T>
    struct basic_point {
        using value_type = T;

        T x;
        T y;

        friend constexpr bool operator==(basic_point, basic_point) noexcept = default;
        friend constexpr std::strong_ordering operator<=>(basic_point, basic_point) noexcept = default;
    };

    /// canvas::basic_offset
    template <__canvas::scalar_numeric_type T>
    struct basic_offset {
        using value_type = T;

        T dx;
        T dy;

        friend constexpr bool operator==(basic_offset, basic_offset) noexcept = default;
        friend constexpr std::strong_ordering operator<=>(basic_offset, basic_offset) noexcept = default;

    };

    /// canvas::basic_extent
    template <__canvas::scalar_numeric_type T>
    struct basic_extent {
        using value_type = T;

        T width;
        T height;

        friend constexpr bool operator==(basic_extent, basic_extent) noexcept = default;
        friend constexpr std::strong_ordering operator<=>(basic_extent, basic_extent) noexcept = default;
    };

    /// canvas::basic_rect
    template <__canvas::scalar_numeric_type T>
    struct basic_rect {
        using value_type = T;
        using origin_type = basic_point<T>;
        using extent_type = basic_extent<T>;

        // origin is at top-left
        basic_point<T> origin;
        basic_extent<T> extent;

        constexpr bool empty() const noexcept {
            return extent.width == 0 || extent.height == 0;
        }

        constexpr explicit operator bool() const noexcept {
            return !empty();
        }

        constexpr basic_point<T> top_left_corner() const noexcept
        { return {.x = origin.x, .y = origin.y}; }
        constexpr basic_point<T> top_right_corner() const noexcept
        { return {.x = origin.x + extent.width, .y = origin.y}; }
        constexpr basic_point<T> bottom_left_corner() const noexcept
        { return {.x = origin.x, .y = origin.y + extent.height}; }
        constexpr basic_point<T> bottom_right_corner() const noexcept
        { return {.x = origin.x + extent.width, .y = origin.y + extent.height}; }

        constexpr auto corners() const noexcept {
            struct return_type {
                T top;    // y-component top-left
                T left;   // x-component top-left
                T bottom; // y-component bottom-right
                T right;  // x-component bottom-right
            };
            const auto [left, top]     = top_left_corner();
            const auto [right, bottom] = bottom_right_corner();
            return return_type {
                .top    = top,
                .left   = left,
                .bottom = bottom,
                .right  = right
            };
        }

        constexpr bool contains(basic_point<T> pos) const noexcept {
            const auto [top, left, bottom, right] = corners();
            return left <= pos.x && pos.x < right &&
                   top  <= pos.y && pos.y <= bottom;
        }

        constexpr basic_rect<T> intersection_of(basic_rect<T> other) const noexcept {
            // TODO: validate

            const auto [top, left, bottom, right] = corners();
            const auto [other_top, other_left, other_bottom, other_right] = other.corners();

            if (left >= other_right ||
                other_left >= right ||
                top >= other_bottom ||
                other_top >= bottom)
                return {};

            const auto common_left   = __algo::max_element({left, other_left});
            const auto common_top    = __algo::max_element({top, other_top});
            const auto common_right  = __algo::min_element({right, other_right});
            const auto common_bottom = __algo::min_element({bottom, other_bottom});

            return {
                .origin {
                    .x = common_left,
                    .y = common_top,
                },
                .extent {
                    .width = common_right - common_left,
                    .height = common_bottom - common_top,
                }
            };
        }

        constexpr bool intersects(basic_rect<T> other) const noexcept
        { return !intersection_of(other).empty(); }

        friend constexpr bool operator==(basic_rect, basic_rect) noexcept = default;
    };

    /// canvas::basic_insets
    template <__canvas::scalar_numeric_type T>
    struct basic_insets {
        using value_type = T;

        T top;
        T right;
        T bottom;
        T left;
    };

} // namespace gold::canvas


#endif // __GOLD_BITS_CANVAS_METRICS_HPP
