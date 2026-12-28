// <gold/bits/linalg/kernels.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_LINALG_KERNELS_HPP
#define __GOLD_BITS_LINALG_KERNELS_HPP

#include <cmath>
#include <concepts>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <bits/stl_algobase.h>
#include <bits/simd_loadstore.h>
#include <gold/bits/linalg/helpers.hpp>

namespace gold::math::linalg::__linalg {

    // View kernels run on validated extents and writable outputs. The
    // caller handles overlap. Noncontiguous views use their accessors.

    // __linalg::multiply_impl
    // - Accumulate a blocked matrix product
    // - input(s): row-major A(m, k), B(k, n), destination out(m, n) and dimensions
    // - output(s): updated destination
    // - constraints: products convertible to F
    // - pre: contiguous buffers, disjoint destination, representable arithmetic
    // - Loads and stores require only the element type alignment.
    // - post: out += A * B, scalar path during constant evaluation
    // - time complexity: O(mkn)
    // - space complexity: O(1)
    template <typename F, typename A, typename B>
    constexpr void multiply_impl(const A* a, const B* b, F* out,
                            std::size_t m, std::size_t k, std::size_t n) {
        if consteval {
            for (std::size_t i = 0; i < m; ++i)
                for (std::size_t t = 0; t < k; ++t)
                    for (std::size_t j = 0; j < n; ++j)
                        out[i * n + j] += F(a[i * k + t]) * b[t * n + j];
            return;
        }
        // Conservative tile sizes. The scalar tail also handles mixed RHS types.
        constexpr std::size_t tile = sizeof(F) <= 4 ? 64 : 32;
        for (std::size_t ii = 0; ii < m; ii += tile)
            for (std::size_t tt = 0; tt < k; tt += tile)
                for (std::size_t jj = 0; jj < n; jj += tile) {
                    const auto end = std::min(jj + tile, n);
                    for (auto i = ii; i < std::min(ii + tile, m); ++i) {
                        F* dst = out + i * n;
                        for (auto t = tt; t < std::min(tt + tile, k); ++t) {
                            const F x = F(a[i * k + t]);
                            const auto src = b + t * n;
                            auto j = jj;
                            if constexpr (std::same_as<F, B> &&
                                          (std::same_as<F, float> || std::same_as<F, double>)) {
                                using V = std::simd::vec<F>;
                                constexpr std::ptrdiff_t width = V::size();
                                const V factor(x);
                                for (; j + width <= end; j += width) {
                                    auto y = std::simd::unchecked_load<V>(src + j, width);
                                    auto z = std::simd::unchecked_load<V>(dst + j, width);
                                    std::simd::unchecked_store(z + factor * y, dst + j, width);
                                }
                            }
                            for (; j < end; ++j) dst[j] += x * src[j];
                        }
                    }
                }
    }

    template <typename O>
    constexpr void normalize_into(O out) {
        using T = typename O::value_type;
        const std::size_t n = out.extent(0);
        T scale {}, sum {};
        for (std::size_t i = 0; i < n; ++i) {
            if (!std::isfinite(out[i]))
                std::__throw_domain_error("linalg: nonfinite vector");
            scale = std::max(scale, std::abs(out[i]));
        }
        if (!scale) std::__throw_domain_error("linalg: zero direction");
        for (std::size_t i = 0; i < n; ++i) {
            out[i] /= scale;
            sum += out[i] * out[i];
        }
        const T length = std::sqrt(sum);
        for (std::size_t i = 0; i < n; ++i) out[i] /= length;
    }

    template <vector_view A, vector_view B, typename O>
    constexpr void add_into(A a, B b, O out) {
        using F = common_t<A, B>;
        for (std::size_t i = 0; i < std::size_t(out.extent(0)); ++i)
            out[i] = F(a[i]) + F(b[i]);
    }

    template <vector_view A, numeric_element U, typename O>
    constexpr void scale_into(A a, U scalar, O out) {
        using F = std::common_type_t<typename A::value_type, U>;
        for (std::size_t i = 0; i < std::size_t(out.extent(0)); ++i)
            out[i] = F(a[i]) * F(scalar);
    }

    // Requires validated equal lengths of three or seven and a disjoint output.
    template <cross_view A, cross_view B, typename O>
    constexpr void cross_into(A a, B b, O out) {
        using F = common_t<A, B>;
        const std::size_t n = a.extent(0);
        for (std::size_t i = 0; i < n; ++i) out[i] = F {};
        auto add = [&](std::size_t i, std::size_t j, std::size_t k) {
            out[i] += F(a[j]) * F(b[k]) - F(a[k]) * F(b[j]);
            out[j] += F(a[k]) * F(b[i]) - F(a[i]) * F(b[k]);
            out[k] += F(a[i]) * F(b[j]) - F(a[j]) * F(b[i]);
        };
        if (n == 3)
            add(0, 1, 2);
        else
            for (std::size_t i = 0; i < 7; ++i)
                add(i, (i + 1) % 7, (i + 3) % 7);
    }

    template <vector_view A, typename O>
    constexpr void normalized_into(A a, O out) {
        using F = real_t<A>;
        for (std::size_t i = 0; i < std::size_t(out.extent(0)); ++i)
            out[i] = F(a[i]);
        normalize_into(out);
    }

    template <vector_view A, vector_view B, typename O>
    constexpr void project_into(A a, B axis, O out) {
        using F = std::common_type_t<real_t<A>, real_t<B>>;
        F scale {}, largest {};
        for (std::size_t i = 0; i < std::size_t(out.extent(0)); ++i) {
            out[i] = F {};
            const F x = F(a[i]), y = F(axis[i]);
            if (!std::isfinite(x) || !std::isfinite(y))
                std::__throw_domain_error("linalg: nonfinite projection");
            scale = std::max(scale, std::abs(y));
            largest = std::max(largest, std::abs(x));
        }
        if (!scale) std::__throw_domain_error("linalg: zero direction");
        if (!largest) return;
        F numerator {}, denominator {};
        for (std::size_t i = 0; i < std::size_t(out.extent(0)); ++i) {
            out[i] = F(axis[i]) / scale;
            numerator += (F(a[i]) / largest) * out[i];
            denominator += out[i] * out[i];
        }
        for (std::size_t i = 0; i < std::size_t(out.extent(0)); ++i)
            out[i] = (out[i] * (numerator / denominator)) * largest;
    }

    template <matrix_view A, typename O>
    constexpr void transposed_into(A a, O out) {
        using F = typename A::value_type;
        for (std::size_t i = 0; i < std::size_t(out.extent(0)); ++i)
            for (std::size_t j = 0; j < std::size_t(out.extent(1)); ++j)
                out[i, j] = F(a[j, i]);
    }

    template <matrix_view A, vector_view V, typename O>
    constexpr void multiply_into(A a, V v, O out) {
        using F = common_t<A, V>;
        const std::size_t n = a.extent(1);
        for (std::size_t i = 0; i < std::size_t(out.extent(0)); ++i) {
            out[i] = F {};
            for (std::size_t j = 0; j < n; ++j)
                out[i] += F(a[i, j]) * F(v[j]);
        }
    }

    template <matrix_view A, matrix_view B, typename O>
    constexpr void multiply_into(A a, B b, O out) {
        using F = common_t<A, B>;
        const std::size_t m = a.extent(0), k = a.extent(1), n = b.extent(1);
        for (std::size_t i = 0; i < m; ++i)
            for (std::size_t j = 0; j < n; ++j)
                out[i, j] = F {};
        if constexpr (contiguous_rows<O> && contiguous_rows<A> && contiguous_rows<B>)
            multiply_impl(a.data_handle(), b.data_handle(), out.data_handle(), m, k, n);
        else
            for (std::size_t i = 0; i < m; ++i)
                for (std::size_t t = 0; t < k; ++t) {
                    const F x = F(a[i, t]);
                    for (std::size_t j = 0; j < n; ++j)
                        out[i, j] += x * F(b[t, j]);
                }
    }

    template <matrix_view A, matrix_view B, typename O>
    constexpr void add_into(A a, B b, O out) {
        using F = common_t<A, B>;
        for (std::size_t i = 0; i < std::size_t(out.extent(0)); ++i)
            for (std::size_t j = 0; j < std::size_t(out.extent(1)); ++j)
                out[i, j] = F(a[i, j]) + F(b[i, j]);
    }

    template <matrix_view A, numeric_element U, typename O>
    constexpr void scale_into(A a, U scalar, O out) {
        using F = std::common_type_t<typename A::value_type, U>;
        for (std::size_t i = 0; i < std::size_t(out.extent(0)); ++i)
            for (std::size_t j = 0; j < std::size_t(out.extent(1)); ++j)
                out[i, j] = F(a[i, j]) * F(scalar);
    }

    template <typename A, typename B>
    constexpr auto dot_impl(A a, B b, std::size_t n) {
        using F = common_t<A, B>;
        F sum {};
        for (std::size_t i = 0; i < n; ++i)
            sum += F(a[i]) * F(b[i]);
        return sum;
    }

    template <typename A>
    constexpr auto norm_1_impl(A v, std::size_t n) {
        using F = real_t<A>;
        F result {};
        for (std::size_t i = 0; i < n; ++i)
            result += std::abs(F(v[i]));
        return result;
    }

    template <typename A>
    constexpr auto norm_inf_impl(A v, std::size_t n) {
        using F = real_t<A>;
        F result {};
        for (std::size_t i = 0; i < n; ++i) {
            const F a = std::abs(F(v[i]));
            if (std::isnan(a)) return a;
            if (a > result) result = a;
        }
        return result;
    }

    template <typename A>
    constexpr auto norm_impl(A v, std::size_t n) {
        using F = real_t<A>;
        F scale {}, sum {};
        for (std::size_t i = 0; i < n; ++i) {
            const F a = std::abs(F(v[i]));
            if (!std::isfinite(a)) return a;
            if (a > scale) {
                const F q = scale / a;
                sum = 1 + sum * q * q;
                scale = a;
            } else if (a) {
                const F q = a / scale;
                sum += q * q;
            }
        }
        return scale * std::sqrt(sum);
    }

    template <typename A>
    constexpr auto trace_impl(A a, std::size_t n) {
        typename A::value_type sum {};
        for (std::size_t i = 0; i < n; ++i)
            sum += typename A::value_type(a[i, i]);
        return sum;
    }

    // Dense owning storage kernels. The two buffers may be identical, and
    // each buffer must contain n elements. Arithmetic must be representable.
    template <typename T>
    constexpr void add_in_place(T* dst, const T* src, std::size_t n) {
        for (std::size_t i = 0; i < n; ++i) dst[i] += src[i];
    }

    template <typename T>
    constexpr void subtract_in_place(T* dst, const T* src, std::size_t n) {
        for (std::size_t i = 0; i < n; ++i) dst[i] -= src[i];
    }

    template <typename T>
    constexpr void scale_in_place(T* dst, std::size_t n, T scalar) {
        for (std::size_t i = 0; i < n; ++i) dst[i] *= scalar;
    }

    template <typename T>
    constexpr void negate_in_place(T* dst, std::size_t n) {
        for (std::size_t i = 0; i < n; ++i) dst[i] = -dst[i];
    }

} // namespace gold::math::linalg::__linalg

#endif // __GOLD_BITS_LINALG_KERNELS_HPP
