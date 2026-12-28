// <gold/bits/linalg/helpers.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_LINALG_HELPERS_HPP
#define __GOLD_BITS_LINALG_HELPERS_HPP

#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <mdspan>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>
#include <bits/stl_function.h>
#include <gold/bits/functional/invoke.hpp>
#include <gold/bits/linalg/fwd.hpp>

namespace gold::math::linalg {

    // inplace_static_fill[_t]
    struct inplace_static_fill_t { explicit inplace_static_fill_t() = default; };
    inline constexpr inplace_static_fill_t inplace_static_fill {};

    // inplace_dynamic_fill[_t]
    struct inplace_dynamic_fill_t { explicit inplace_dynamic_fill_t() = default; };
    inline constexpr inplace_dynamic_fill_t inplace_dynamic_fill {};

} // namespace gold::math::linalg

namespace gold::math::linalg::__linalg {

    // __linalg::checked_size
    // - Validate and multiply extents
    // - input(s): r and c
    // - output(s): element count
    constexpr auto checked_size(std::size_t r, std::size_t c = 1) {
        if (!r || !c)
            std::__throw_invalid_argument("linalg: empty extent");
        if (r > std::size_t(-1) / c)
            std::__throw_length_error("linalg: extent product overflow");
        return r * c;
    }

    template <typename T, std::size_t N>
    using storage_t = std::conditional_t<N == std::dynamic_extent, std::vector<T>, std::array<T, N>>;

    template <typename>
    inline constexpr bool is_mdspan = false;

    template <typename T, typename E, typename L, typename A>
    inline constexpr bool is_mdspan<std::mdspan<T, E, L, A>> = true;

    // Require readable arithmetic values. Proxy references are converted
    // explicitly before doing arithmetic. Never bypass a custom accessor.
    template <typename V>
    concept readable = is_mdspan<V> && numeric_element<typename V::value_type>
        && std::convertible_to<typename V::reference, typename V::value_type>
        && (sizeof(typename V::index_type) <= sizeof(std::size_t));

    template <typename V>
    concept vector_view = readable<V> && (V::rank() == 1) && (V::static_extent(0) != 0);

    template <typename V>
    concept matrix_view = readable<V> && (V::rank() == 2)
        && (V::static_extent(0) != 0 && V::static_extent(1) != 0);

    template <std::size_t N, std::size_t M>
    inline constexpr bool compatible = N == std::dynamic_extent || M == std::dynamic_extent || N == M;

    template <typename A, typename B>
    concept compatible_lengths = vector_view<A> && vector_view<B>
        && compatible<A::static_extent(0), B::static_extent(0)>;

    template <typename A>
    concept cross_view = vector_view<A> &&
        (compatible<A::static_extent(0), 3> || compatible<A::static_extent(0), 7>);

    template <typename A>
    concept square_view = matrix_view<A> && compatible<A::static_extent(0), A::static_extent(1)>;

    template <typename A>
    using real_t = std::conditional_t<std::integral<typename A::value_type>, double, typename A::value_type>;

    template <typename A, typename B>
    using common_t = std::common_type_t<typename A::value_type, typename B::value_type>;

    template <typename A>
    inline constexpr bool contiguous_rows =
        std::same_as<typename A::layout_type, std::layout_right> &&
        std::same_as<typename A::accessor_type, std::default_accessor<typename A::element_type>> &&
        !std::is_volatile_v<typename A::element_type>;

    constexpr void check_equal(std::size_t a, std::size_t b) {
        if (!a || a != b)
            std::__throw_invalid_argument("linalg: incompatible or empty dimensions");
    }

    // The destination must store the natural result type. A const mdspan
    // handle is fine, but its elements must be writable.
    template <typename O, typename T>
    concept writable = readable<O> && std::same_as<typename O::value_type, T>
        && !std::is_const_v<typename O::element_type>
        && ((vector_view<O> && requires(O out, T x) { out[0] = x; }) ||
            (matrix_view<O> && requires(O out, T x) { out[0, 0] = x; }));

    template <typename O, typename T, std::size_t N>
    concept vector_out = vector_view<O> && writable<O, T> && compatible<O::static_extent(0), N>;

    template <typename O, typename T, std::size_t R, std::size_t C>
    concept matrix_out = matrix_view<O> && writable<O, T>
        && compatible<O::static_extent(0), R> && compatible<O::static_extent(1), C>;

    template <typename O, typename T, typename A>
    concept output_for = (vector_view<A> && vector_out<O, T, A::static_extent(0)>) ||
        (matrix_view<A> && matrix_out<O, T, A::static_extent(0), A::static_extent(1)>);

    template <typename O>
    constexpr void check_output(O out, std::size_t rows, std::size_t cols = 1) {
        check_equal(rows, out.extent(0));
        if constexpr (matrix_view<O>) check_equal(cols, out.extent(1));
        if (!out.is_unique())
            std::__throw_invalid_argument("linalg: output mapping must be unique");
    }

    // Default accessors expose an address interval even for padded layouts.
    // Conservatively stage custom accessors and unrelated constexpr pointers.
    template <typename A, typename B>
    constexpr bool may_overlap(A a, B b) {
        if constexpr (std::same_as<typename A::accessor_type, std::default_accessor<typename A::element_type>> &&
                      std::same_as<typename B::accessor_type, std::default_accessor<typename B::element_type>>) {
            if !consteval {
                std::less<const volatile void*> less;
                return less(a.data_handle(), b.data_handle() + b.mapping().required_span_size()) &&
                       less(b.data_handle(), a.data_handle() + a.mapping().required_span_size());
            }
        }
        return true;
    }

    // Adapt rank-one RHS storage to the same elimination kernel as a matrix.
    template <typename O>
    struct elimination_view {
        O view;
        constexpr std::size_t row_size() const { return view.extent(0); }
        constexpr std::size_t column_size() const {
            if constexpr (vector_view<O>) return 1;
            else return view.extent(1);
        }
        constexpr decltype(auto) operator[](std::size_t i, std::size_t j) const {
            if constexpr (vector_view<O>) return view[i];
            else return view[i, j];
        }
    };

    // Dense temporary storage for overlapping outputs and elimination.
    // Fixed extents stay on the stack. No dependency on basic_vec or basic_mat.
    template <typename T, typename E>
    class dense_buffer {
        static constexpr std::size_t s_count_ = [] {
            if constexpr (E::rank_dynamic() != 0) return std::dynamic_extent;
            else if constexpr (E::rank() == 1) return std::size_t(E::static_extent(0));
            else return checked_size(E::static_extent(0), E::static_extent(1));
        }();

        [[no_unique_address]] E m_shape_;
        storage_t<T, s_count_> m_data_ {};

      public:
        constexpr explicit dense_buffer(E shape) : m_shape_(shape) {
            if constexpr (s_count_ == std::dynamic_extent)
                m_data_.resize(checked_size(row_size(), column_size()));
        }

        constexpr std::size_t row_size() const { return m_shape_.extent(0); }
        constexpr std::size_t column_size() const {
            if constexpr (E::rank() == 1) return 1;
            else return m_shape_.extent(1);
        }

        constexpr T& operator[](std::size_t i, std::size_t j) {
            return m_data_[i * column_size() + j];
        }

        constexpr auto view() { return std::mdspan<T, E>(m_data_.data(), m_shape_); }
    };

    template <typename O, typename A>
    constexpr void copy_into(O out, A a) {
        using T = typename O::value_type;
        const std::size_t n = out.extent(0);
        if constexpr (vector_view<O>) {
            for (std::size_t i = 0; i < n; ++i) out[i] = T(a[i]);
        } else {
            const std::size_t m = out.extent(1);
            for (std::size_t i = 0; i < n; ++i)
                for (std::size_t j = 0; j < m; ++j)
                    out[i, j] = T(a[i, j]);
        }
    }

    template <typename T, matrix_view A>
    constexpr auto copy_matrix(A a) {
        dense_buffer<T, typename A::extents_type> out(a.extents());
        copy_into(out.view(), a);
        return out;
    }

    template <typename O, typename F, typename... Inputs>
    constexpr void write_result(O out, F kernel, Inputs... inputs) {
        if constexpr (std::same_as<typename O::reference, typename O::value_type&>) {
            if (!(may_overlap(out, inputs) || ...)) {
                gold::invoke(kernel, out);
                return;
            }
        }
        using T = typename O::value_type;
        dense_buffer<T, typename O::extents_type> tmp(out.extents());
        gold::invoke(kernel, tmp.view());
        copy_into(out, tmp.view());
    }

    // check_tolerance
    // - Validate a relative tolerance
    // - input(s): tol
    // - constraints: long double
    // - pre: none
    // - post: throws invalid_argument outside [0, 1)
    // - time complexity: O(1)
    // - space complexity: O(1)
    constexpr void check_tolerance(long double tol) {
        if (!(tol >= 0 && tol < 1))
            std::__throw_invalid_argument("linalg: invalid tolerance");
    }

    template <typename A>
    inline constexpr long double tolerance = 64.L * std::numeric_limits<real_t<A>>::epsilon();

    template <typename... T>
    constexpr void check_finite(T... values) {
        if (!(std::isfinite(values) && ...))
            std::__throw_domain_error("linalg: nonfinite transform parameter");
    }

    // store_transform
    // - Copy a square table of coefficients through the destination accessor
    // - input(s): rows in mathematical order, independent of output layout
    // - output(s): writable mdspan out
    // - constraints: matching 3 x 3 or 4 x 4 matrix
    // - pre: unique destination mapping
    // - post: out[i, j] equals rows[i][j]
    template <std::size_t N, typename O>
        requires ((N == 3 || N == 4) && matrix_out<O, typename O::value_type, N, N>)
    constexpr void store_transform(O out, const typename O::value_type (&rows)[N][N]) {
        check_output(out, N, N);
        for (std::size_t i = 0; i < N; ++i)
            for (std::size_t j = 0; j < N; ++j)
                out[i, j] = rows[i][j];
    }

    constexpr void check_cross_size(std::size_t n) {
        if (n != 3 && n != 7)
            std::__throw_invalid_argument("linalg: cross requires length 3 or 7");
    }

} // namespace gold::math::linalg::__linalg

#endif // __GOLD_BITS_LINALG_HELPERS_HPP
