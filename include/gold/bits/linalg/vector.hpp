// <gold/bits/linalg/vector.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_LINALG_VECTOR_HPP
#define __GOLD_BITS_LINALG_VECTOR_HPP

#include <concepts>
#include <cstddef>
#include <limits>
#include <mdspan>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <gold/bits/linalg/algorithms.hpp>

namespace gold::math::linalg::__linalg {

    template <typename T, std::size_t N>
    constexpr auto make_vector(std::size_t n) {
        if constexpr (N == std::dynamic_extent)
            return basic_vec<T>(inplace_dynamic_fill, n);
        else
            return basic_vec<T, N> {};
    }

} // namespace gold::math::linalg::__linalg

namespace gold::math::linalg {

    // dot
    // - Accumulate products in index order
    // - input(s): two vectors
    // - output(s): common scalar
    // - constraints: equal lengths
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <typename T, std::size_t R, typename U, std::size_t P>
        requires (__linalg::compatible<R, P>)
    constexpr auto dot(const basic_vec<T, R>& lhs, const basic_vec<U, P>& other) {
        return linalg::dot(lhs.get_mdspan(), other.get_mdspan());
    }

    // add
    // - Add matching coordinates
    // - input(s): two vectors
    // - output(s): common-type vector
    // - constraints: equal lengths
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(n)
    template <typename T, std::size_t R, typename U, std::size_t P>
        requires (__linalg::compatible<R, P>)
    constexpr auto add(const basic_vec<T, R>& lhs, const basic_vec<U, P>& other) {
        auto a = lhs.get_mdspan();
        auto b = other.get_mdspan();
        using F = std::common_type_t<T, U>;
        __linalg::check_equal(a.extent(0), b.extent(0));
        auto out = __linalg::make_vector<F, R>(a.extent(0));
        __linalg::add_into(a, b, out.get_mdspan());
        return out;
    }

    // scale
    // - Scale coordinates
    // - input(s): vector and signed scalar
    // - output(s): common-type vector
    // - constraints: rank one
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(n)
    template <typename T, std::size_t R, __linalg::numeric_element U>
    constexpr auto scale(const basic_vec<T, R>& lhs, U scalar) {
        auto a = lhs.get_mdspan();
        using F = std::common_type_t<T, U>;
        auto out = __linalg::make_vector<F, R>(a.extent(0));
        __linalg::scale_into(a, scalar, out.get_mdspan());
        return out;
    }

    // cross
    // - Use cyclic triples (i, i + 1, i + 3) modulo seven in 7D
    // - input(s): two vectors
    // - output(s): common-type vector
    // - constraints: equal lengths of 3 or 7
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(1)
    // - space complexity: O(1)
    template <typename T, std::size_t R, typename U, std::size_t P>
        requires (__linalg::compatible<R, P> &&
                  (R == 3 || R == 7 || R == std::dynamic_extent) &&
                  (P == 3 || P == 7 || P == std::dynamic_extent))
    constexpr auto cross(const basic_vec<T, R>& lhs, const basic_vec<U, P>& other) {
        auto a = lhs.get_mdspan();
        auto b = other.get_mdspan();
        using F = std::common_type_t<T, U>;
        const std::size_t n = a.extent(0);
        __linalg::check_equal(n, b.extent(0));
        __linalg::check_cross_size(n);
        auto out = __linalg::make_vector<F, R>(n);
        __linalg::cross_into(a, b, out.get_mdspan());
        return out;
    }

    // norm_1
    // - Sum the absolute values
    // - input(s): vector
    // - output(s): real scalar, double for integral input
    // - constraints: rank one
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <typename T, std::size_t R>
    constexpr auto norm_1(const basic_vec<T, R>& lhs) {
        return linalg::norm_1(lhs.get_mdspan());
    }

    // norm_inf
    // - Find the largest absolute value
    // - input(s): vector
    // - output(s): real scalar, double for integral input
    // - constraints: rank one
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <typename T, std::size_t R>
    constexpr auto norm_inf(const basic_vec<T, R>& lhs) {
        return linalg::norm_inf(lhs.get_mdspan());
    }

    // norm
    // - Compute the scaled Euclidean length
    // - input(s): vector
    // - output(s): real scalar, double for integral input
    // - constraints: rank one
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <typename T, std::size_t R>
    constexpr auto norm(const basic_vec<T, R>& lhs) {
        return linalg::norm(lhs.get_mdspan());
    }

    // normalized
    // - Scale to unit length
    // - input(s): finite nonzero vector
    // - output(s): real vector
    // - constraints: rank one
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(n)
    template <typename T, std::size_t R>
    constexpr auto normalized(const basic_vec<T, R>& lhs) {
        auto a = lhs.get_mdspan();
        using F = typename basic_vec<T, R>::real_type;
        auto out = __linalg::make_vector<F, R>(a.extent(0));
        __linalg::normalized_into(a, out.get_mdspan());
        return out;
    }

    // projected_onto
    // - Project onto the line through the axis
    // - input(s): finite vector and finite nonzero axis
    // - output(s): common real vector
    // - constraints: equal lengths
    // - pre: nonempty operands, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(n)
    template <typename T, std::size_t R, typename U, std::size_t P>
        requires (__linalg::compatible<R, P>)
    constexpr auto projected_onto(const basic_vec<T, R>& lhs, const basic_vec<U, P>& other) {
        auto a = lhs.get_mdspan();
        auto axis = other.get_mdspan();
        using F = std::common_type_t<typename basic_vec<T, R>::real_type, typename basic_vec<U, P>::real_type>;
        __linalg::check_equal(a.extent(0), axis.extent(0));
        auto out = __linalg::make_vector<F, R>(a.extent(0));
        __linalg::project_into(a, axis, out.get_mdspan());
        return out;
    }

    /// linalg::basic_vec
    template <typename T, std::size_t N>
        requires __linalg::numeric_element<T> &&
                 __linalg::valid_size_for_vec<N>
    class basic_vec {
        static constexpr bool has_dynamic_storage = N == std::dynamic_extent;
        __linalg::storage_t<T, N> m_base_ {};

        // mf_check_
        // - Check matching shapes
        constexpr void mf_check_(const basic_vec& rhs) const {
            if (size() != rhs.size())
                std::__throw_invalid_argument("linalg: vector lengths differ");
        }

      public:
        using value_type = T;
        using real_type = std::conditional_t<std::integral<T>, double, T>;
        using tolerance_type = long double;

        // Relative cutoff for numerical comparisons. Exact equality is unchanged.
        static constexpr tolerance_type default_tolerance =
            64.L * std::numeric_limits<real_type>::epsilon();
        using reference = T&;
        using const_reference = const T&;

        // basic_vec
        // - Construct a vector
        // - output(s): n vector
        // - constraints: fixed extent
        // - pre: none
        // - post: all entries are zero
        // - time complexity: O(n)
        // - space complexity: O(n)
        constexpr basic_vec() requires (!has_dynamic_storage) = default;

        // basic_vec
        // - Construct a vector
        // - input(s): entries in storage order
        // - output(s): n vector
        // - constraints: convertible values matching the fixed size or nonempty dynamic pack
        // - pre: representable conversions
        // - post: entries retain argument order
        // - time complexity: O(n)
        // - space complexity: O(n)
        template <typename... U>
            requires (sizeof...(U) > 0 && (has_dynamic_storage || sizeof...(U) == N) && (std::convertible_to<U, T> && ...))
        constexpr basic_vec(U... x) noexcept(!has_dynamic_storage) : m_base_ { static_cast<T>(x)... } {}

        // basic_vec
        // - Construct a vector
        // - input(s): fill tag and x
        // - output(s): n vector
        // - constraints: fixed extent
        // - pre: none
        // - post: every entry equals x
        // - time complexity: O(n)
        // - space complexity: O(n)
        constexpr basic_vec(inplace_static_fill_t, T x) noexcept requires (!has_dynamic_storage) {
            m_base_.fill(x);
        }

        // basic_vec
        // - Construct a vector
        // - input(s): fill tag, dimensions and optional value
        // - output(s): n vector
        // - constraints: dynamic storage
        // - pre: positive representable size
        // - post: every entry equals x
        // - time complexity: O(n)
        // - space complexity: O(n)
        constexpr basic_vec(inplace_dynamic_fill_t, std::size_t n, T x = {}) requires has_dynamic_storage
        : m_base_(__linalg::checked_size(n), x) {}

        // basic_vec
        // - Construct a vector
        // - input(s): source vector
        // - output(s): n vector
        // - constraints: compatible fixed extents or dynamic destination
        // - pre: values convertible without range errors
        // - post: shape preserved, entries converted to T
        // - time complexity: O(n)
        // - space complexity: O(n)
        template <typename U, std::size_t P>
            requires (has_dynamic_storage || N == P)
        constexpr explicit(N == P) basic_vec(const basic_vec<U, P>& x) {
            if constexpr (has_dynamic_storage)
                m_base_.resize(x.size());
            for (std::size_t i = 0; i < size(); ++i)
                m_base_[i] = static_cast<T>(x[i]);
        }

        // static_size
        static consteval std::size_t static_size() { return N; }

        // size
        constexpr std::size_t size() const noexcept { return m_base_.size(); }

        // operator[]
        // - Access one element without bounds checks
        constexpr T& operator[](std::size_t i) noexcept { return m_base_[i]; }
        constexpr const T& operator[](std::size_t i) const noexcept { return m_base_[i]; }

        // get_mdspan
        // - Borrow the underlying storage
        // - output(s): rank-one mdspan
        // - time complexity: O(1)
        // - space complexity: O(1)
        constexpr auto get_mdspan() noexcept {
            return std::mdspan<T, std::extents<std::size_t, N>>(m_base_.data(), size());
        }
        constexpr auto get_mdspan() const noexcept {
            return std::mdspan<const T, std::extents<std::size_t, N>>(m_base_.data(), size());
        }

        // dot
        // - Accumulate products in index order
        // - input(s): two vectors
        // - output(s): T
        // - constraints: compatible lengths
        // - pre: equal lengths and representable arithmetic
        // - post: operands unchanged
        // - time complexity: O(n)
        // - space complexity: O(1)
        constexpr T dot(const basic_vec& rhs) const {
            return linalg::dot(*this, rhs);
        }

        // cross
        // - Compute the oriented cross product
        // - input(s): two vectors
        // - output(s): same-length T vector
        // - constraints: extent 3, 7 or dynamic
        // - pre: equal lengths of 3 or 7 and representable arithmetic
        // - post: 7D orientation uses (i, i + 1, i + 3) modulo 7
        // - time complexity: O(1)
        // - space complexity: O(1)
        constexpr basic_vec cross(const basic_vec& rhs) const requires (N == 3 || N == 7 || has_dynamic_storage) {
            return linalg::cross(*this, rhs);
        }

        // norm_1
        // - Sum the absolute values
        // - output(s): real_type
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: zero vector gives zero
        // - time complexity: O(n)
        // - space complexity: O(1)
        constexpr auto norm_1() const {
            return linalg::norm_1(*this);
        }

        // norm_inf
        // - Find the largest absolute value
        // - output(s): real_type
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: zero vector gives zero
        // - time complexity: O(n)
        // - space complexity: O(1)
        constexpr auto norm_inf() const {
            return linalg::norm_inf(*this);
        }

        // norm
        // - Compute a scaled Euclidean length
        // - output(s): real_type
        // - constraints: signed arithmetic elements
        // - pre: none
        // - post: zero vector gives zero
        // - time complexity: O(n)
        // - space complexity: O(1)
        constexpr auto norm() const {
            return linalg::norm(*this);
        }

        // normalized
        // - Normalize by scaled Euclidean length
        // - output(s): vector of real_type
        // - constraints: signed arithmetic elements
        // - pre: finite nonzero vector
        // - post: unit length within rounding error
        // - time complexity: O(n)
        // - space complexity: O(n)
        constexpr auto normalized() const {
            return linalg::normalized(*this);
        }

        // set_normalized
        // - Normalize by scaled Euclidean length
        // - output(s): *this by reference
        // - constraints: floating-point T
        // - pre: finite nonzero vector
        // - post: unit length within rounding error
        // - time complexity: O(n)
        // - space complexity: O(1)
        constexpr basic_vec& set_normalized() requires std::floating_point<T> {
            __linalg::normalize_into(get_mdspan());
            return *this;
        }

        // projected_onto
        // - Project onto a line through the origin
        // - input(s): axis
        // - output(s): common real vector
        // - constraints: compatible extents
        // - pre: finite equal-length vectors and nonzero axis
        // - post: result parallel to axis
        // - time complexity: O(n)
        // - space complexity: O(n)
        template <__linalg::numeric_element U, std::size_t P>
            requires (has_dynamic_storage || P == std::dynamic_extent || P == N)
        constexpr auto projected_onto(const basic_vec<U, P>& axis) const {
            return linalg::projected_onto(*this, axis);
        }

        // operator+=
        // - Add corresponding entries
        // - input(s): two vectors
        // - output(s): *this by reference
        // - constraints: signed arithmetic elements
        // - pre: matching shapes and representable arithmetic
        // - post: left operand updated
        // - time complexity: O(n)
        // - space complexity: O(1)
        constexpr basic_vec& operator+=(const basic_vec& rhs) {
            mf_check_(rhs);
            __linalg::add_in_place(m_base_.data(), rhs.m_base_.data(), size());
            return *this;
        }

        // operator+
        // - Add corresponding entries
        // - input(s): two vectors
        // - output(s): same-type vector
        // - constraints: signed arithmetic elements
        // - pre: matching shapes and representable arithmetic
        // - post: result preserves shape
        // - time complexity: O(n)
        // - space complexity: O(n)
        friend constexpr basic_vec operator+(basic_vec lhs, const basic_vec& rhs) {
            lhs += rhs;
            return lhs;
        }

        // operator-=
        // - Subtract corresponding entries
        // - input(s): two vectors
        // - output(s): *this by reference
        // - constraints: signed arithmetic elements
        // - pre: matching shapes and representable arithmetic
        // - post: left operand updated
        // - time complexity: O(n)
        // - space complexity: O(1)
        constexpr basic_vec& operator-=(const basic_vec& rhs) {
            mf_check_(rhs);
            __linalg::subtract_in_place(m_base_.data(), rhs.m_base_.data(), size());
            return *this;
        }

        // operator-
        // - Subtract corresponding entries
        // - input(s): two vectors
        // - output(s): same-type vector
        // - constraints: signed arithmetic elements
        // - pre: matching shapes and representable arithmetic
        // - post: result preserves shape
        // - time complexity: O(n)
        // - space complexity: O(n)
        friend constexpr basic_vec operator-(basic_vec lhs, const basic_vec& rhs) {
            lhs -= rhs;
            return lhs;
        }

        // operator*=
        // - Scale every entry
        // - input(s): vector and scalar
        // - output(s): *this by reference
        // - constraints: signed arithmetic elements
        // - pre: representable arithmetic
        // - post: left operand updated
        // - time complexity: O(n)
        // - space complexity: O(1)
        constexpr basic_vec& operator*=(T rhs) {
            __linalg::scale_in_place(m_base_.data(), size(), rhs);
            return *this;
        }

        // operator*
        // - Scale every entry
        // - input(s): vector and scalar
        // - output(s): same-type vector
        // - constraints: signed arithmetic elements
        // - pre: representable arithmetic
        // - post: result preserves shape
        // - time complexity: O(n)
        // - space complexity: O(n)
        friend constexpr basic_vec operator*(basic_vec lhs, T rhs) {
            lhs *= rhs;
            return lhs;
        }

        // operator*
        // - Scale every entry
        // - input(s): vector and scalar
        // - output(s): same-type vector
        // - constraints: signed arithmetic elements
        // - pre: representable arithmetic
        // - post: result preserves shape
        // - time complexity: O(n)
        // - space complexity: O(n)
        friend constexpr basic_vec operator*(T lhs, basic_vec rhs) {
            rhs *= lhs;
            return rhs;
        }

        // operator-
        // - Negate all entries
        // - input(s): vector
        // - output(s): same-type vector
        // - constraints: signed arithmetic elements
        // - pre: representable arithmetic
        // - post: result preserves shape
        // - time complexity: O(n)
        // - space complexity: O(n)
        friend constexpr basic_vec operator-(basic_vec x) {
            __linalg::negate_in_place(x.m_base_.data(), x.size());
            return x;
        }

        // operator==
        friend constexpr bool operator==(const basic_vec&, const basic_vec&) = default;
    };

    template <typename T, typename... Ts>
        requires (__linalg::numeric_element<T> && (std::convertible_to<Ts, T> && ...))
    basic_vec(T, Ts...) -> basic_vec<T, 1 + sizeof...(Ts)>;

} // namespace gold::math::linalg

#endif // __GOLD_BITS_LINALG_VECTOR_HPP
