#include <gold/linalg>
#include <gold/math>

#include <array>
#include <cassert>
#include <cstddef>
#include <limits>
#include <mdspan>
#include <ranges>
#include <utility>
#include <bits/simd_loadstore.h>

using namespace gold::linalg;

namespace {

template <typename T>
concept rvalue_column = requires(T t) { std::move(t).column(0); };

template <typename T>
concept rvalue_diagonal = requires(T t) { std::move(t).diagonal(); };

static_assert(!rvalue_column<mat_3x3i> && !rvalue_diagonal<mat_3x3i>);
static_assert(std::same_as<decltype(std::declval<const mat_3x3i&>().column(0)[0]), const int&>);
static_assert(std::same_as<decltype(std::declval<mat_3x3i&>().diagonal()[0]), int&>);

template <typename A, typename B>
concept two_view_add = requires(A a, B b) { gold::linalg::add(a, b); };

template <typename A, typename B, typename O>
concept can_add_into = requires(A a, B b, O out) { gold::linalg::add(a, b, out); };

using V = std::mdspan<int, std::extents<std::size_t, 3>>;
using CV = std::mdspan<const int, std::extents<std::size_t, 3>>;
static_assert(!two_view_add<V, V> && !two_view_add<V, vec_3i> && !two_view_add<vec_3i, V>);
static_assert(can_add_into<CV, CV, V> && !can_add_into<CV, CV, CV>);

void check_views() {
    mat_3x3i m{1, 2, 3, 4, 5, 6, 7, 8, 9};
    auto column = m.column(1);
    auto diagonal = m.diagonal(-1);
    assert(column[2] == 8 && diagonal[1] == 8);
    column[0] = 20;
    auto transpose = transposed_view(m.get_mdspan());
    transpose[2, 0] = 30;
    assert((m[0, 1] == 20 && m[0, 2] == 30));

    using S = std::mdspan<int, std::extents<std::size_t, 3>, std::layout_stride>;
    const S::mapping_type stride(S::extents_type{}, std::array<std::size_t, 1>{2});
    int data[]{1, -1, 2, -1, 3, -1, 4, -1};
    S input(data, stride), output(data + 2, stride);
    auto b = vec_3i{1, 1, 1};
    add(input, b.get_mdspan(), output);
    assert((data[2] == 2 && data[4] == 3 && data[6] == 4));
    for (unsigned i : {1u, 3u, 5u, 7u}) assert(data[i] == -1);

    using M = std::mdspan<int, std::extents<std::size_t, 2, std::dynamic_extent>>;
    int left[]{1, 2, 3, 4, 5, 6}, dest[6]{};
    M a(left, 3), out(dest, 3);
    scale(a, 2, out);
    assert((out[1, 2] == 12));
    auto t = transposed_view(a);
    assert((t.extent(0) == 3 && t.extent(1) == 2 && t[2, 1] == 6));

    using L = std::mdspan<const int, std::extents<int, 2, 3>, std::layout_stride>;
    using R = std::mdspan<const int, std::extents<int, 3, 2>, std::layout_stride>;
    using O = std::mdspan<int, std::extents<int, 2, 2>, std::layout_stride>;
    const int padded_left[]{1, 2, 3, -7, 4, 5, 6};
    const int padded_right[]{1, 2, -8, 3, 4, -8, 5, 6};
    int padded_output[]{-9, -9, -9, -9, -9, -9};
    const L l(padded_left, L::mapping_type(L::extents_type{}, std::array{4, 1}));
    const R r(padded_right, R::mapping_type(R::extents_type{}, std::array{3, 1}));
    O product(padded_output + 1, O::mapping_type(O::extents_type{}, std::array{3, 1}));
    multiply(l, r, product);
    assert((product[0, 0] == 22 && product[0, 1] == 28 && product[1, 0] == 49 && product[1, 1] == 64));
    assert(padded_output[0] == -9 && padded_output[3] == -9);
}

template <typename F>
void compare_products() {
    using M = std::mdspan<F, std::dextents<std::size_t, 2>>;
    constexpr std::size_t lane = std::simd::vec<F>::size();
    constexpr std::size_t tile = sizeof(F) <= 4 ? 64 : 32;
    constexpr std::size_t rows = 3, inner = tile + 1;
    for (const auto cols : {lane > 1 ? lane - 1 : 1, lane, lane + 1, tile - 1, tile, tile + 1}) {
        alignas(64) std::array<F, rows * inner + 1> left{};
        alignas(64) std::array<F, inner * (tile + 1) + 1> right{};
        alignas(64) std::array<F, rows * (tile + 1) + 2> output{};
        output.fill(F(-99));
        M a(left.data() + 1, rows, inner), b(right.data() + 1, inner, cols);
        M out(output.data() + 1, rows, cols);
        for (std::size_t i = 0; i < rows; ++i)
            for (std::size_t k = 0; k < inner; ++k)
                a[i, k] = F(int((i + k) % 7) - 3);
        for (std::size_t k = 0; k < inner; ++k)
            for (std::size_t j = 0; j < cols; ++j)
                b[k, j] = F(int((2 * k + j) % 9) - 4);

        multiply(a, b, out);

        const auto indices = std::views::iota(std::size_t{0}, inner);
        for (std::size_t i = 0; i < rows; ++i) {
            const auto row = indices | std::views::transform([&](auto k) { return a[i, k]; });
            for (std::size_t j = 0; j < cols; ++j) {
                const auto column = indices | std::views::transform([&](auto k) { return b[k, j]; });
                assert((out[i, j] == gold::math::inner_product(row, column)));
            }
        }
        assert(output[0] == -99 && output[rows * cols + 1] == -99);
    }
}

void check_simd() {
    compare_products<float>();
    compare_products<double>();
    basic_mat<float> zero(inplace_dynamic_fill, 4, 17);
    assert(zero.is_zero());
    zero[3, 16] = std::numeric_limits<float>::quiet_NaN();
    assert(!zero.is_zero());
}

} // namespace

int main() {
    check_views();
    check_simd();
}
