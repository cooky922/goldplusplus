// <gold/bits/linalg/algorithms.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_LINALG_ALGORITHMS_HPP
#define __GOLD_BITS_LINALG_ALGORITHMS_HPP

#include <cstddef>
#include <type_traits>
#include <gold/bits/linalg/kernels.hpp>

namespace gold::math::linalg {

    // View algorithms borrow readable, nonempty mdspans. Dynamic shape
    // mismatches throw invalid_argument before any element is accessed.
    // dot
    // - Accumulate products in index order
    // - input(s): two vectors
    // - output(s): common scalar
    // - constraints: equal lengths
    // - pre: nonempty readable views, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <__linalg::vector_view A, __linalg::vector_view B>
        requires __linalg::compatible_lengths<A, B>
    constexpr auto dot(A a, B b) {
        const std::size_t n = a.extent(0);
        __linalg::check_equal(n, b.extent(0));
        return __linalg::dot_impl(a, b, n);
    }

    // add
    // - Add matching coordinates
    // - input(s): two vectors
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: equal lengths
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(n)
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::vector_view A, __linalg::vector_view B, typename O>
        requires __linalg::compatible_lengths<A, B> &&
                 __linalg::output_for<O, __linalg::common_t<A, B>, A> &&
                 __linalg::output_for<O, __linalg::common_t<A, B>, B>
    constexpr void add(A a, B b, O out) {
        __linalg::check_equal(a.extent(0), b.extent(0));
        __linalg::check_output(out, a.extent(0));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::add_into(a, b, dst);
        }, a, b);
    }

    // scale
    // - Scale coordinates
    // - input(s): vector and signed scalar
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: rank one
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(n)
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::vector_view A, __linalg::numeric_element U, typename O>
        requires __linalg::output_for<O, std::common_type_t<typename A::value_type, U>, A>
    constexpr void scale(A a, U scalar, O out) {
        __linalg::check_output(out, a.extent(0));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::scale_into(a, scalar, dst);
        }, a);
    }

    // cross
    // - Use cyclic triples (i, i + 1, i + 3) modulo seven in 7D
    // - input(s): two vectors
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: equal lengths of 3 or 7
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(1)
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::cross_view A, __linalg::cross_view B, typename O>
        requires __linalg::compatible_lengths<A, B> &&
                 __linalg::output_for<O, __linalg::common_t<A, B>, A> &&
                 __linalg::output_for<O, __linalg::common_t<A, B>, B> && __linalg::cross_view<O>
    constexpr void cross(A a, B b, O out) {
        __linalg::check_equal(a.extent(0), b.extent(0));
        __linalg::check_output(out, a.extent(0));
        __linalg::check_cross_size(a.extent(0));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::cross_into(a, b, dst);
        }, a, b);
    }

    // norm_1
    // - Sum the absolute values
    // - input(s): vector
    // - output(s): real scalar, double for integral input
    // - constraints: rank one
    // - pre: nonempty readable views, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <__linalg::vector_view A>
    constexpr auto norm_1(A v) {
        const auto n = __linalg::checked_size(v.extent(0));
        return __linalg::norm_1_impl(v, n);
    }

    // norm_inf
    // - Find the largest absolute value
    // - input(s): vector
    // - output(s): real scalar, double for integral input
    // - constraints: rank one
    // - pre: nonempty readable views, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <__linalg::vector_view A>
    constexpr auto norm_inf(A v) {
        const auto n = __linalg::checked_size(v.extent(0));
        return __linalg::norm_inf_impl(v, n);
    }

    // norm
    // - Compute the scaled Euclidean length
    // - input(s): vector
    // - output(s): real scalar, double for integral input
    // - constraints: rank one
    // - pre: nonempty readable views, representable arithmetic
    // - post: input storage unchanged
    // - time complexity: O(n)
    // - space complexity: O(1)
    template <__linalg::vector_view A>
    constexpr auto norm(A v) {
        const std::size_t n = __linalg::checked_size(v.extent(0));
        return __linalg::norm_impl(v, n);
    }

    // normalized
    // - Scale to unit length
    // - input(s): finite nonzero vector
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: rank one
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(n)
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::vector_view A, typename O>
        requires __linalg::output_for<O, __linalg::real_t<A>, A>
    constexpr void normalized(A a, O out) {
        __linalg::check_output(out, a.extent(0));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::normalized_into(a, dst);
        }, a);
    }

    // projected_onto
    // - Project onto the line through the axis
    // - input(s): finite vector and finite nonzero axis
    // - output(s): writable mdspan out, with the natural result type and shape
    // - constraints: equal lengths
    // - pre: nonempty readable views, representable arithmetic
    // - post: out contains the result, including when storage overlaps
    // - time complexity: O(n)
    // - space complexity: O(1) plus result-sized scratch when staged
    template <__linalg::vector_view A, __linalg::vector_view B, typename O>
        requires __linalg::compatible_lengths<A, B> &&
                 __linalg::output_for<O, std::common_type_t<__linalg::real_t<A>, __linalg::real_t<B>>, A> &&
                 __linalg::output_for<O, std::common_type_t<__linalg::real_t<A>, __linalg::real_t<B>>, B>
    constexpr void projected_onto(A a, B axis, O out) {
        __linalg::check_equal(a.extent(0), axis.extent(0));
        __linalg::check_output(out, a.extent(0));
        __linalg::write_result(out, [&](auto dst) {
            __linalg::project_into(a, axis, dst);
        }, a, axis);
    }

} // namespace gold::math::linalg

#endif // __GOLD_BITS_LINALG_ALGORITHMS_HPP
