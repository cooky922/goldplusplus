// <gold/bits/linalg/transform.hpp> - gold++ library

// Copyright (C) [ 2021 - 2026 ] - present Desmond Gold

#pragma once
#ifndef __GOLD_BITS_LINALG_TRANSFORM_HPP
#define __GOLD_BITS_LINALG_TRANSFORM_HPP

#include <array>
#include <cmath>
#include <cstddef>
#include <mdspan>
#include <stdexcept>
#include <type_traits>
#include <gold/bits/linalg/matrix.hpp>

namespace gold::math::linalg::__linalg {

    template <typename V, std::size_t N>
    concept coordinates = vector_view<V> && compatible<V::static_extent(0), N>;

    template <std::size_t N, typename T, typename V>
    constexpr auto read_coordinates(V v) {
        check_equal(N, v.extent(0));
        std::array<T, N> x {};
        for (std::size_t i = 0; i < N; ++i) {
            x[i] = T(v[i]);
            check_finite(x[i]);
        }
        return x;
    }

    template <typename T, std::size_t N>
    constexpr auto as_vector_view(std::array<T, N>& a) {
        return std::mdspan<T, std::extents<std::size_t, N>>(a.data());
    }

} // namespace gold::math::linalg::__linalg

namespace gold::math::linalg {

    // conventions:
    // => Column vectors.
    // => A * B applies B first.
    // => Angles are in radians.
    // => Right-handed coordinates, +Y up and -Z forward in camera space.
    // => The physical layout of an mdspan does not change these conventions.

    /// linalg::basic_transform
    // A fixed affine matrix with final row [0, ..., 0, 1]. No cached state.
    // Modifiers left-multiply so calls execute in written order.
    // All operations require representable arithmetic. N is limited to 2 or 3.
    template <__linalg::transform_scalar T, std::size_t N>
        requires (N == 2 || N == 3)
    class basic_transform {
      public:
        using value_type = T;
        using vector_type = basic_vec<T, N>;
        using linear_type = basic_mat<T, N, N>;
        using matrix_type = basic_mat<T, N + 1, N + 1>;
        static constexpr std::size_t dimension = N;

      private:
        // Implicit copy and move operations give independent value semantics.
        matrix_type m_base_ = matrix_type::identity();

        // Rotate two rows, including translation, without a matrix product.
        constexpr void mf_rotate_(std::size_t i, std::size_t k, T radians) {
            __linalg::check_finite(radians);
            const T c = std::cos(radians), s = std::sin(radians);
            for (std::size_t j = 0; j <= N; ++j) {
                const T x = m_base_[i, j], y = m_base_[k, j];
                m_base_[i, j] = c * x - s * y;
                m_base_[k, j] = s * x + c * y;
            }
        }

        // The last row is implicit in this product. Computing into a new
        // matrix keeps both inputs intact even during self-composition.
        static constexpr basic_transform s_product_(const basic_transform& a, const basic_transform& b) {
            basic_transform out;
            for (std::size_t i = 0; i < N; ++i)
                for (std::size_t j = 0; j <= N; ++j) {
                    T sum = j == N ? a.m_base_[i, N] : T {};
                    for (std::size_t k = 0; k < N; ++k)
                        sum += a.m_base_[i, k] * b.m_base_[k, j];
                    out.m_base_[i, j] = sum;
                }
            return out;
        }

        enum class kind { point, direction, normal };

        template <kind K, typename V, typename O>
        constexpr void mf_apply_(V v, O out) const {
            using F = typename O::value_type;
            __linalg::check_output(out, N);
            auto x = __linalg::read_coordinates<N, F>(v);
            if constexpr (K == kind::normal) {
                // Solve L^T y = x. Keep the original length convention.
                F data[N * N] {};
                for (std::size_t i = 0; i < N; ++i)
                    for (std::size_t j = 0; j < N; ++j)
                        data[i * N + j] = F(m_base_[j, i]);
                using View = std::mdspan<F, std::extents<std::size_t, N, N>>;
                __linalg::elimination_view linear { View(data) };
                __linalg::elimination_view rhs { __linalg::as_vector_view(x) };
                __linalg::solve_into(linear, rhs);
                for (std::size_t i = 0; i < N; ++i) out[i] = x[i];
            } else {
                for (std::size_t i = 0; i < N; ++i) {
                    F sum {};
                    if constexpr (K == kind::point) sum = F(m_base_[i, N]);
                    for (std::size_t j = 0; j < N; ++j)
                        sum += F(m_base_[i, j]) * x[j];
                    out[i] = sum;
                }
            }
        }

      public:

        // basic_transform
        // - Construct identity or validate a homogeneous matrix
        // - input(s): optional matrix
        // - output(s): affine transform
        // - constraints: N is 2 or 3
        // - pre: none
        // - post: nonfinite and nonaffine matrices are rejected
        constexpr basic_transform() noexcept = default;

        constexpr explicit basic_transform(const matrix_type& m) : m_base_(m) {
            for (std::size_t j = 0; j <= N; ++j) {
                if (m[N, j] != T(j == N))
                    std::__throw_invalid_argument("linalg: expected an affine matrix");
                for (std::size_t i = 0; i < N; ++i)
                    __linalg::check_finite(m[i, j]);
            }
        }

        // identity
        // - Construct the identity transform
        // - output(s): basic_transform
        // - constraints: N is 2 or 3
        // - pre: none
        // - post: all coordinates preserved
        static constexpr basic_transform identity() noexcept { return {}; }

        // matrix
        // - Expose the full homogeneous matrix
        // - output(s): read-only reference for lvalues, value for temporaries
        // - constraints: N is 2 or 3
        // - pre: keep the owner alive while borrowing
        // - post: source unchanged
        constexpr const matrix_type& matrix() const& noexcept { return m_base_; }
        constexpr matrix_type matrix() const&& noexcept { return m_base_; }

        // get_mdspan
        // - Borrow the homogeneous matrix
        // - output(s): read-only row-major mdspan
        // - constraints: lvalues only
        // - pre: owner outlives the view
        // - post: source unchanged
        constexpr auto get_mdspan() const& noexcept { return m_base_.get_mdspan(); }
        auto get_mdspan() const&& = delete;

        // copy_to
        // - Export the matrix in the destination layout
        // - input(s): out
        // - output(s): writable mdspan
        // - constraints: matching shape and scalar type
        // - pre: unique destination mapping
        // - post: out contains every matrix element
        template <typename O>
            requires __linalg::matrix_out<O, T, N + 1, N + 1>
        constexpr void copy_to(O out) const {
            __linalg::check_output(out, N + 1, N + 1);
            __linalg::copy_into(out, get_mdspan());
        }

        // linear_part
        // - Extract the linear block
        // - output(s): linear_type
        // - constraints: N is 2 or 3
        // - pre: none
        // - post: source unchanged
        constexpr linear_type linear_part() const {
            linear_type out {};
            for (std::size_t i = 0; i < N; ++i)
                for (std::size_t j = 0; j < N; ++j)
                    out[i, j] = m_base_[i, j];
            return out;
        }

        // translation_part
        // - Extract the current image of the origin
        // - output(s): vector_type
        // - constraints: N is 2 or 3
        // - pre: none
        // - post: source unchanged
        constexpr vector_type translation_part() const {
            vector_type out {};
            for (std::size_t i = 0; i < N; ++i) out[i] = m_base_[i, N];
            return out;
        }

        // reset
        // - Restore identity
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2 or 3
        // - pre: none
        // - post: transform updated in written order
        constexpr basic_transform& reset() & {
            m_base_ = matrix_type::identity();
            return *this;
        }

        constexpr basic_transform reset() && {
            return this->reset();
        }

        // translate
        // - Translate by a displacement
        // - input(s): v
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2 or 3
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& translate(const vector_type& v) & {
            for (std::size_t i = 0; i < N; ++i) __linalg::check_finite(v[i]);
            for (std::size_t i = 0; i < N; ++i)
                m_base_[i, N] += v[i];
            return *this;
        }

        constexpr basic_transform translate(const vector_type& v) && {
            return this->translate(v);
        }

        // translation
        // - Translate by a displacement starting from identity
        // - input(s): v
        // - output(s): basic_transform
        // - constraints: N is 2 or 3
        // - pre: finite operands
        // - post: returns a new transform
        static constexpr basic_transform translation(const vector_type& v) {
            return basic_transform {}.translate(v);
        }

        // translate
        // - Translate by a displacement
        // - input(s): x, y
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& translate(T x, T y) & requires (N == 2) {
            translate(vector_type { x, y });
            return *this;
        }

        constexpr basic_transform translate(T x, T y) && requires (N == 2) {
            return this->translate(x, y);
        }

        // translation
        // - Translate by a displacement starting from identity
        // - input(s): x, y
        // - output(s): basic_transform
        // - constraints: N is 2
        // - pre: finite operands
        // - post: returns a new transform
        static constexpr basic_transform translation(T x, T y) requires (N == 2) {
            return basic_transform {}.translate(x, y);
        }

        // translate
        // - Translate by a displacement
        // - input(s): x, y, z
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 3
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& translate(T x, T y, T z) & requires (N == 3) {
            translate(vector_type { x, y, z });
            return *this;
        }

        constexpr basic_transform translate(T x, T y, T z) && requires (N == 3) {
            return this->translate(x, y, z);
        }

        // translation
        // - Translate by a displacement starting from identity
        // - input(s): x, y, z
        // - output(s): basic_transform
        // - constraints: N is 3
        // - pre: finite operands
        // - post: returns a new transform
        static constexpr basic_transform translation(T x, T y, T z) requires (N == 3) {
            return basic_transform {}.translate(x, y, z);
        }

        // scale
        // - Scale about the origin
        // - input(s): v
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2 or 3
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& scale(const vector_type& v) & {
            for (std::size_t i = 0; i < N; ++i) __linalg::check_finite(v[i]);
            for (std::size_t i = 0; i < N; ++i)
                for (std::size_t j = 0; j <= N; ++j)
                    m_base_[i, j] *= v[i];
            return *this;
        }

        constexpr basic_transform scale(const vector_type& v) && {
            return this->scale(v);
        }

        // scaling
        // - Scale about the origin starting from identity
        // - input(s): v
        // - output(s): basic_transform
        // - constraints: N is 2 or 3
        // - pre: finite operands
        // - post: returns a new transform
        static constexpr basic_transform scaling(const vector_type& v) {
            return basic_transform {}.scale(v);
        }

        // scale
        // - Scale about the origin
        // - input(s): x, y
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& scale(T x, T y) & requires (N == 2) {
            scale(vector_type { x, y });
            return *this;
        }

        constexpr basic_transform scale(T x, T y) && requires (N == 2) {
            return this->scale(x, y);
        }

        // scaling
        // - Scale about the origin starting from identity
        // - input(s): x, y
        // - output(s): basic_transform
        // - constraints: N is 2
        // - pre: finite operands
        // - post: returns a new transform
        static constexpr basic_transform scaling(T x, T y) requires (N == 2) {
            return basic_transform {}.scale(x, y);
        }

        // scale
        // - Scale about the origin
        // - input(s): x, y, z
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 3
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& scale(T x, T y, T z) & requires (N == 3) {
            scale(vector_type { x, y, z });
            return *this;
        }

        constexpr basic_transform scale(T x, T y, T z) && requires (N == 3) {
            return this->scale(x, y, z);
        }

        // scaling
        // - Scale about the origin starting from identity
        // - input(s): x, y, z
        // - output(s): basic_transform
        // - constraints: N is 3
        // - pre: finite operands
        // - post: returns a new transform
        static constexpr basic_transform scaling(T x, T y, T z) requires (N == 3) {
            return basic_transform {}.scale(x, y, z);
        }

        // scale
        // - Scale uniformly
        // - input(s): factor
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2 or 3
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& scale(T factor) & {
            scale(vector_type(inplace_static_fill, factor));
            return *this;
        }

        constexpr basic_transform scale(T factor) && {
            return this->scale(factor);
        }

        // scaling
        // - Scale uniformly starting from identity
        // - input(s): factor
        // - output(s): basic_transform
        // - constraints: N is 2 or 3
        // - pre: finite operands
        // - post: returns a new transform
        static constexpr basic_transform scaling(T factor) {
            return basic_transform {}.scale(factor);
        }

        // rotate
        // - Rotate in the XY plane
        // - input(s): radians
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& rotate(T radians) & requires (N == 2) {
            mf_rotate_(0, 1, radians);
            return *this;
        }

        constexpr basic_transform rotate(T radians) && requires (N == 2) {
            return this->rotate(radians);
        }

        // rotation
        // - Rotate in the XY plane starting from identity
        // - input(s): radians
        // - output(s): basic_transform
        // - constraints: N is 2
        // - pre: finite operands
        // - post: returns a new transform
        static constexpr basic_transform rotation(T radians) requires (N == 2) {
            return basic_transform {}.rotate(radians);
        }

        // rotate_x
        // - Rotate around +X
        // - input(s): radians
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 3
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& rotate_x(T radians) & requires (N == 3) {
            mf_rotate_(1, 2, radians);
            return *this;
        }

        constexpr basic_transform rotate_x(T radians) && requires (N == 3) {
            return this->rotate_x(radians);
        }

        // rotation_x
        // - Rotate around +X starting from identity
        // - input(s): radians
        // - output(s): basic_transform
        // - constraints: N is 3
        // - pre: finite operands
        // - post: returns a new transform
        static constexpr basic_transform rotation_x(T radians) requires (N == 3) {
            return basic_transform {}.rotate_x(radians);
        }

        // rotate_y
        // - Rotate around +Y
        // - input(s): radians
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 3
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& rotate_y(T radians) & requires (N == 3) {
            mf_rotate_(2, 0, radians);
            return *this;
        }

        constexpr basic_transform rotate_y(T radians) && requires (N == 3) {
            return this->rotate_y(radians);
        }

        // rotation_y
        // - Rotate around +Y starting from identity
        // - input(s): radians
        // - output(s): basic_transform
        // - constraints: N is 3
        // - pre: finite operands
        // - post: returns a new transform
        static constexpr basic_transform rotation_y(T radians) requires (N == 3) {
            return basic_transform {}.rotate_y(radians);
        }

        // rotate_z
        // - Rotate around +Z
        // - input(s): radians
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 3
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& rotate_z(T radians) & requires (N == 3) {
            mf_rotate_(0, 1, radians);
            return *this;
        }

        constexpr basic_transform rotate_z(T radians) && requires (N == 3) {
            return this->rotate_z(radians);
        }

        // rotation_z
        // - Rotate around +Z starting from identity
        // - input(s): radians
        // - output(s): basic_transform
        // - constraints: N is 3
        // - pre: finite operands
        // - post: returns a new transform
        static constexpr basic_transform rotation_z(T radians) requires (N == 3) {
            return basic_transform {}.rotate_z(radians);
        }

        // rotate
        // - Rotate around an arbitrary axis
        // - input(s): axis, radians
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 3
        // - pre: finite angle and finite nonzero axis
        // - post: transform updated in written order
        constexpr basic_transform& rotate(const vector_type& axis, T radians) & requires (N == 3) {
            __linalg::check_finite(radians);
            const auto v = axis.normalized();
            const T x = v[0], y = v[1], z = v[2];
            const T c = std::cos(radians), s = std::sin(radians), d = 1 - c;
            basic_transform r;
            __linalg::store_transform<4>(r.m_base_.get_mdspan(), {
                { c + x * x * d, x * y * d - z * s, x * z * d + y * s, 0 },
                { y * x * d + z * s, c + y * y * d, y * z * d - x * s, 0 },
                { z * x * d - y * s, z * y * d + x * s, c + z * z * d, 0 },
                { 0, 0, 0, 1 }
            });
            *this = s_product_(r, *this);
            return *this;
        }

        constexpr basic_transform rotate(const vector_type& axis, T radians) && requires (N == 3) {
            return this->rotate(axis, radians);
        }

        // rotation
        // - Rotate around an arbitrary axis starting from identity
        // - input(s): axis, radians
        // - output(s): basic_transform
        // - constraints: N is 3
        // - pre: finite angle and finite nonzero axis
        // - post: returns a new transform
        static constexpr basic_transform rotation(const vector_type& axis, T radians) requires (N == 3) {
            return basic_transform {}.rotate(axis, radians);
        }

        // reflect
        // - Reflect across the line or plane through the origin
        // - input(s): normal
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2 or 3
        // - pre: finite nonzero normal
        // - post: transform updated in written order
        constexpr basic_transform& reflect(const vector_type& normal) & {
            const auto u = normal.normalized();
            basic_transform r;
            for (std::size_t i = 0; i < N; ++i)
                for (std::size_t j = 0; j < N; ++j)
                    r.m_base_[i, j] -= 2 * u[i] * u[j];
            *this = s_product_(r, *this);
            return *this;
        }

        constexpr basic_transform reflect(const vector_type& normal) && {
            return this->reflect(normal);
        }

        // reflection
        // - Reflect across the line or plane through the origin starting from identity
        // - input(s): normal
        // - output(s): basic_transform
        // - constraints: N is 2 or 3
        // - pre: finite nonzero normal
        // - post: returns a new transform
        static constexpr basic_transform reflection(const vector_type& normal) {
            return basic_transform {}.reflect(normal);
        }

        // shear
        // - Add a multiple of one coordinate to another
        // - input(s): dst, src, factor
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2 or 3
        // - pre: distinct valid axis indices and finite factor
        // - post: transform updated in written order
        constexpr basic_transform& shear(std::size_t dst, std::size_t src, T factor) & {
            if (dst >= N || src >= N || dst == src)
                std::__throw_invalid_argument("linalg: invalid shear axes");
            __linalg::check_finite(factor);
            for (std::size_t j = 0; j <= N; ++j)
                m_base_[dst, j] += factor * m_base_[src, j];
            return *this;
        }

        constexpr basic_transform shear(std::size_t dst, std::size_t src, T factor) && {
            return this->shear(dst, src, factor);
        }

        // shearing
        // - Add a multiple of one coordinate to another starting from identity
        // - input(s): dst, src, factor
        // - output(s): basic_transform
        // - constraints: N is 2 or 3
        // - pre: distinct valid axis indices and finite factor
        // - post: returns a new transform
        static constexpr basic_transform shearing(std::size_t dst, std::size_t src, T factor) {
            return basic_transform {}.shear(dst, src, factor);
        }

        // look_at
        // - Build a right-handed world-to-camera transform
        // - input(s): eye, target, up
        // - output(s): basic_transform
        // - constraints: N is 3
        // - pre: distinct positions and nonparallel up vector
        // - post: source unchanged
        static constexpr basic_transform look_at(const vector_type& eye, const vector_type& target,
                                                 const vector_type& up) requires (N == 3) {
            const auto f = (target - eye).normalized();
            const auto r = f.cross(up.normalized()).normalized();
            const auto u = r.cross(f).normalized();
            return basic_transform(matrix_type {
                 r[0],  r[1],  r[2], -r.dot(eye),
                 u[0],  u[1],  u[2], -u.dot(eye),
                -f[0], -f[1], -f[2],  f.dot(eye),
                 T(0), T(0), T(0), T(1)
            });
        }

        // apply_point
        // - Apply the linear block and translation
        // - input(s): v and optional destination out
        // - output(s): common-type vector or writes to out
        // - constraints: N coordinates, writable common-type destination for views
        // - pre: finite coordinates
        // - post: input and output may overlap
        template <__linalg::coordinates<N> V, typename O>
            requires __linalg::vector_out<O, std::common_type_t<T, typename V::value_type>, N>
        constexpr void apply_point(V v, O out) const {
            mf_apply_<kind::point>(v, out);
        }

        template <__linalg::numeric_element U = T>
        constexpr auto apply_point(const basic_vec<U, N>& v) const {
            basic_vec<std::common_type_t<T, U>, N> out {};
            apply_point(v.get_mdspan(), out.get_mdspan());
            return out;
        }

        // apply_direction
        // - Apply only the linear block
        // - input(s): v and optional destination out
        // - output(s): common-type vector or writes to out
        // - constraints: N coordinates, writable common-type destination for views
        // - pre: finite coordinates
        // - post: input and output may overlap
        template <__linalg::coordinates<N> V, typename O>
            requires __linalg::vector_out<O, std::common_type_t<T, typename V::value_type>, N>
        constexpr void apply_direction(V v, O out) const {
            mf_apply_<kind::direction>(v, out);
        }

        template <__linalg::numeric_element U = T>
        constexpr auto apply_direction(const basic_vec<U, N>& v) const {
            basic_vec<std::common_type_t<T, U>, N> out {};
            apply_direction(v.get_mdspan(), out.get_mdspan());
            return out;
        }

        // apply_normal
        // - Apply the inverse transpose without renormalizing
        // - input(s): v and optional destination out
        // - output(s): common-type vector or writes to out
        // - constraints: N coordinates, writable common-type destination for views
        // - pre: finite coordinates and nonsingular linear block
        // - post: input and output may overlap
        template <__linalg::coordinates<N> V, typename O>
            requires __linalg::vector_out<O, std::common_type_t<T, typename V::value_type>, N>
        constexpr void apply_normal(V v, O out) const {
            mf_apply_<kind::normal>(v, out);
        }

        template <__linalg::numeric_element U = T>
        constexpr auto apply_normal(const basic_vec<U, N>& v) const {
            basic_vec<std::common_type_t<T, U>, N> out {};
            apply_normal(v.get_mdspan(), out.get_mdspan());
            return out;
        }

        // normal_matrix
        // - Compute a reusable inverse transpose
        // - output(s): linear_type
        // - constraints: N is 2 or 3
        // - pre: nonsingular linear block
        // - post: source unchanged
        constexpr linear_type normal_matrix() const { return linear_part().inversed().transposed(); }

        // inversed
        // - Invert the linear block and apply it to the negated displacement
        // - output(s): basic_transform
        // - constraints: N is 2 or 3
        // - pre: nonsingular linear block
        // - post: source unchanged
        constexpr basic_transform inversed() const {
            const auto inv = linear_part().inversed();
            const auto shift = inv * (-translation_part());
            basic_transform out;
            for (std::size_t i = 0; i < N; ++i) {
                for (std::size_t j = 0; j < N; ++j)
                    out.m_base_[i, j] = inv[i, j];
                out.m_base_[i, N] = shift[i];
            }
            return out;
        }

        // set_inversed
        // - Replace with the inverse
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2 or 3
        // - pre: nonsingular linear block
        // - post: transform updated in written order
        constexpr basic_transform& set_inversed() & {
            *this = inversed();
            return *this;
        }

        constexpr basic_transform set_inversed() && {
            return this->set_inversed();
        }

        // compose_after
        // - Left-multiply by other, applying other last
        // - input(s): other
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2 or 3
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& compose_after(const basic_transform& other) & {
            *this = s_product_(other, *this);
            return *this;
        }

        constexpr basic_transform compose_after(const basic_transform& other) && {
            return this->compose_after(other);
        }

        // compose_before
        // - Right-multiply by other, applying other first
        // - input(s): other
        // - output(s): *this for lvalues, value for temporaries
        // - constraints: N is 2 or 3
        // - pre: finite operands
        // - post: transform updated in written order
        constexpr basic_transform& compose_before(const basic_transform& other) & {
            *this = s_product_(*this, other);
            return *this;
        }

        constexpr basic_transform compose_before(const basic_transform& other) && {
            return this->compose_before(other);
        }

        // operator*=
        // - Right-multiply by another transform
        // - input(s): rhs
        // - output(s): *this
        // - constraints: N is 2 or 3
        // - pre: finite operands
        // - post: rhs acts first
        constexpr basic_transform& operator*=(const basic_transform& rhs) { return compose_before(rhs); }

        // operator*
        // - Compose two affine transforms
        // - input(s): a, b
        // - output(s): basic_transform
        // - constraints: N is 2 or 3
        // - pre: finite operands
        // - post: result applies b first and a second
        friend constexpr basic_transform operator*(const basic_transform& a, const basic_transform& b) {
            return s_product_(a, b);
        }

        // is_identity
        // - Test exact equality with the identity
        // - output(s): bool
        // - constraints: N is 2 or 3
        // - pre: none
        // - post: source unchanged
        constexpr bool is_identity() const noexcept { return m_base_.is_identity(); }

        // is_invertible
        // - Check numerical rank of the linear block
        // - input(s): relative tolerance
        // - output(s): bool
        // - constraints: N is 2 or 3
        // - pre: 0 <= tol < 1
        // - post: source unchanged
        constexpr bool is_invertible(long double tol = linear_type::default_tolerance) const {
            return linear_part().is_invertible(tol);
        }

        friend constexpr bool operator==(const basic_transform&, const basic_transform&) = default;
    };

} // namespace gold::math::linalg

#endif // __GOLD_BITS_LINALG_TRANSFORM_HPP
