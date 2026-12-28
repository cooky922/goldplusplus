// <gold/bits/linalg/projection.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_LINALG_PROJECTION_HPP
#define __GOLD_BITS_LINALG_PROJECTION_HPP

#include <cmath>
#include <numbers>
#include <stdexcept>
#include <gold/bits/linalg/matrix.hpp>

namespace gold::math::linalg {

    // conventions:
    // => Column vectors.
    // => A * B applies B first.
    // => Angles are in radians.
    // => Right-handed coordinates, +Y up and -Z forward in camera space.
    // => The physical layout of an mdspan does not change these conventions.

    /// linalg::clip_depth
    enum class clip_depth { negative_one_to_one, zero_to_one };

    //// Projection matrices
    // perspective
    // - Map camera space to homogeneous clip space
    // - input(s): fov_y, aspect, z_near, z_far, depth
    // - output(s): writable mdspan out
    // - constraints: compatible extents and exact result element type
    // - pre: 0 < fov_y < pi, aspect > 0, 0 < z_near < z_far
    // - post: out contains the result, allowing overlap
    template <__linalg::transform_scalar T, typename O>
        requires (__linalg::matrix_out<O, T, 4, 4>)
    constexpr void perspective(T fov_y, T aspect, T z_near, T z_far, clip_depth depth, O out) {
        __linalg::check_finite(fov_y, aspect, z_near, z_far);
        const T low = depth == clip_depth::zero_to_one ? T(0) : T(-1);
        if (!(fov_y > 0 && fov_y < std::numbers::pi_v<T> && aspect > 0 &&
              z_near > 0 && z_far > z_near))
            std::__throw_invalid_argument("linalg: invalid perspective frustum");
        const T f = T(1) / std::tan(fov_y / 2);
        const T q = z_far / (z_far - z_near);
        __linalg::store_transform<4>(out, {
            { f / aspect, 0, 0, 0 },
            { 0, f, 0, 0 },
            { 0, 0, low * (q - 1) - q, (low - 1) * q * z_near },
            { 0, 0, -1, 0 }
        });
    }

    // orthographic
    // - Map camera space to homogeneous clip space
    // - input(s): left, right, bottom, top, z_near, z_far, depth
    // - output(s): writable mdspan out
    // - constraints: compatible extents and exact result element type
    // - pre: nonzero width and height, z_near < z_far
    // - post: out contains the result, allowing overlap
    template <__linalg::transform_scalar T, typename O>
        requires (__linalg::matrix_out<O, T, 4, 4>)
    constexpr void orthographic(T left, T right, T bottom, T top, T z_near, T z_far, clip_depth depth, O out) {
        __linalg::check_finite(left, right, bottom, top, z_near, z_far);
        const T low = depth == clip_depth::zero_to_one ? T(0) : T(-1);
        if (left == right || bottom == top || z_far <= z_near)
            std::__throw_invalid_argument("linalg: invalid orthographic volume");
        const T w = right - left, h = top - bottom, d = z_far - z_near;
        __linalg::store_transform<4>(out, {
            { T(2) / w, 0, 0, -(right + left) / w },
            { 0, T(2) / h, 0, -(top + bottom) / h },
            { 0, 0, (low - 1) / d, low + (low - 1) * z_near / d },
            { 0, 0, 0, 1 }
        });
    }

    // orthographic
    // - Map a 2D rectangle onto [-1, 1] in both dimensions
    // - input(s): left, right, bottom, top
    // - output(s): writable 3 x 3 mdspan
    // - constraints: floating-point coordinates and matching output
    // - pre: finite bounds and nonzero spans
    // - post: left and bottom map to -1, right and top to +1
    template <__linalg::transform_scalar T, typename O>
        requires __linalg::matrix_out<O, T, 3, 3>
    constexpr void orthographic(T left, T right, T bottom, T top, O out) {
        __linalg::check_finite(left, right, bottom, top);
        if (left == right || bottom == top)
            std::__throw_invalid_argument("linalg: empty 2D rectangle");
        const T w = right - left, h = top - bottom;
        __linalg::store_transform<3>(out, {
            { T(2) / w, 0, -(right + left) / w },
            { 0, T(2) / h, -(top + bottom) / h },
            { 0, 0, 1 }
        });
    }

    // perspective
    // - Map camera space to homogeneous clip space
    // - input(s): fov_y, aspect, z_near, z_far, depth
    // - output(s): mat_4x4<T>
    // - constraints: floating-point parameters
    // - pre: 0 < fov_y < pi, aspect > 0, 0 < z_near < z_far
    // - post: inputs unchanged
    template <__linalg::transform_scalar T>
    constexpr auto perspective(T fov_y, T aspect, T z_near, T z_far, clip_depth depth = clip_depth::negative_one_to_one) {
        mat_4x4<T> out {};
        linalg::perspective(fov_y, aspect, z_near, z_far, depth, out.get_mdspan());
        return out;
    }

    // orthographic
    // - Map camera space to homogeneous clip space
    // - input(s): left, right, bottom, top, z_near, z_far, depth
    // - output(s): mat_4x4<T>
    // - constraints: floating-point parameters
    // - pre: nonzero width and height, z_near < z_far
    // - post: inputs unchanged
    template <__linalg::transform_scalar T>
    constexpr auto orthographic(T left, T right, T bottom, T top, T z_near, T z_far, clip_depth depth = clip_depth::negative_one_to_one) {
        mat_4x4<T> out {};
        linalg::orthographic(left, right, bottom, top, z_near, z_far, depth, out.get_mdspan());
        return out;
    }

    // orthographic
    // - Map a 2D rectangle onto [-1, 1] in both dimensions
    // - input(s): left, right, bottom, top
    // - output(s): mat_3x3<T>
    // - constraints: floating-point coordinates
    // - pre: finite bounds and nonzero spans
    // - post: left and bottom map to -1, right and top to +1
    template <__linalg::transform_scalar T>
    constexpr auto orthographic(T left, T right, T bottom, T top) {
        mat_3x3<T> out {};
        linalg::orthographic(left, right, bottom, top, out.get_mdspan());
        return out;
    }

} // namespace gold::math::linalg

#endif // __GOLD_BITS_LINALG_PROJECTION_HPP
