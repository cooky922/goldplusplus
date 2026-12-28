// <gold/bits/linalg/fwd.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_LINALG_FWD_HPP
#define __GOLD_BITS_LINALG_FWD_HPP

#include <cstddef>
#include <concepts>
#include <span>
#include <type_traits>

namespace gold::math::linalg::__linalg {

    /// __linalg::numeric_element
    template <typename T>
    concept numeric_element = std::is_arithmetic_v<T>
                           && std::is_signed_v<T> && std::same_as<T, std::remove_cv_t<T>>;

    /// __linalg::all_static_or_all_dynamic
    template <std::size_t R, std::size_t C>
    constexpr bool all_static_or_all_dynamic =
        (R == std::dynamic_extent && C == std::dynamic_extent) ||
        (R != std::dynamic_extent && C != std::dynamic_extent);

    /// __linalg::valid_size_for_vec
    template <std::size_t N>
    constexpr bool valid_size_for_vec =
        (N != 0);

    /// __linalg::valid_size_for_mat
    template <std::size_t R, std::size_t C>
    constexpr bool valid_size_for_mat =
        (R != 0) && (C != 0) &&
        all_static_or_all_dynamic<R, C>;

    template <typename T>
    concept transform_scalar = numeric_element<T> && std::floating_point<T>;

} // namespace gold::math::linalg::__linalg

namespace gold::math::linalg {

    /// linalg::basic_vec [fwd]
    template <typename T, std::size_t N = std::dynamic_extent>
        requires __linalg::numeric_element<T> &&
                 __linalg::valid_size_for_vec<N>
    class basic_vec;

    /// linalg::vec_2
    template <typename T>
    using vec_2 = basic_vec<T, 2>;

    using vec_2i = vec_2<int>;
    using vec_2f = vec_2<float>;
    using vec_2d = vec_2<double>;

    /// linalg::vec_3
    template <typename T>
    using vec_3 = basic_vec<T, 3>;

    using vec_3i = vec_3<int>;
    using vec_3f = vec_3<float>;
    using vec_3d = vec_3<double>;

    /// linalg::vec_4
    template <typename T>
    using vec_4 = basic_vec<T, 4>;

    using vec_4i = vec_4<int>;
    using vec_4f = vec_4<float>;
    using vec_4d = vec_4<double>;

    /// linalg::vec_7
    template <typename T>
    using vec_7 = basic_vec<T, 7>;

    using vec_7i = vec_7<int>;
    using vec_7f = vec_7<float>;
    using vec_7d = vec_7<double>;

    /// linalg::basic_mat [fwd]
    template <typename T, std::size_t R = std::dynamic_extent,
                          std::size_t C = std::dynamic_extent>
        requires __linalg::numeric_element<T> &&
                 __linalg::valid_size_for_mat<R, C>
    class basic_mat;

    /// linalg::mat_2x2
    template <typename T>
    using mat_2x2 = basic_mat<T, 2, 2>;

    using mat_2x2i = mat_2x2<int>;
    using mat_2x2f = mat_2x2<float>;
    using mat_2x2d = mat_2x2<double>;

    /// linalg::mat_3x3
    template <typename T>
    using mat_3x3 = basic_mat<T, 3, 3>;

    using mat_3x3i = mat_3x3<int>;
    using mat_3x3f = mat_3x3<float>;
    using mat_3x3d = mat_3x3<double>;

    /// linalg::mat_4x4
    template <typename T>
    using mat_4x4 = basic_mat<T, 4, 4>;

    using mat_4x4i = mat_4x4<int>;
    using mat_4x4f = mat_4x4<float>;
    using mat_4x4d = mat_4x4<double>;

    template <__linalg::transform_scalar T, std::size_t N>
        requires (N == 2 || N == 3)
    class basic_transform;

    template <typename T>
    using transform_2 = basic_transform<T, 2>;

    template <typename T>
    using transform_3 = basic_transform<T, 3>;

    using transform_2f = transform_2<float>;
    using transform_2d = transform_2<double>;
    using transform_3f = transform_3<float>;
    using transform_3d = transform_3<double>;

} // namespace gold::math::linalg

namespace gold {
    namespace linalg = math::linalg;
} // namespace gold

#endif // __GOLD_BITS_LINALG_FWD_HPP
