#include <gold/bits/linalg/fwd.hpp>

namespace la = gold::math::linalg;
static_assert(std::same_as<gold::linalg::vec_3f, la::basic_vec<float, 3>>);
static_assert(std::same_as<la::mat_4x4d, la::basic_mat<double, 4, 4>>);
static_assert(std::same_as<la::transform_3d, la::basic_transform<double, 3>>);

void accept(la::vec_2i&, la::vec_7d*, la::basic_vec<int>*,
            la::mat_2x2f&, la::basic_mat<double>*, la::transform_2d&);

template <typename T>
concept vector_element = requires { typename la::basic_vec<T, 2>; };
static_assert(vector_element<int> && !vector_element<bool> && !vector_element<unsigned>);

template <std::size_t R, std::size_t C>
concept matrix_shape = requires { typename la::basic_mat<int, R, C>; };
static_assert(matrix_shape<2, 3> && matrix_shape<std::dynamic_extent, std::dynamic_extent>);
static_assert(!matrix_shape<2, std::dynamic_extent> && !matrix_shape<0, 3>);

#include <gold/linalg>
#include <gold/numeric>

#include <cassert>
#include <cmath>
#include <limits>
#include <utility>

using namespace gold::linalg;

static_assert(std::same_as<decltype(basic_vec{1, 2, 3}), vec_3i>);
static_assert(noexcept(vec_2i{}.get_mdspan()));
static_assert(noexcept(mat_2x2i{}.is_zero()));

namespace {

constexpr bool arithmetic() {
    vec_3i a{1, 2, 3};
    const vec_3i b{2, 5, 7};
    auto copy = a;
    a += b;
    a -= b;
    a *= 2;
    return copy == b - vec_3i{1, 3, 4} && a == -vec_3i{-2, -4, -6}
        && a.dot(b) == 66 && scale(copy, 0.5) == vec_3d{0.5, 1, 1.5}
        && projected_onto(copy, vec_3i{1, 0, 0}) == vec_3d{1, 0, 0}
        && copy.norm_1() == 6 && copy.norm_inf() == 3;
}
static_assert(arithmetic());
static_assert(cross(vec_3i{1, 0, 0}, vec_3i{0, 1, 0}) == vec_3i{0, 0, 1});
static_assert(vec_7i{1, 0, 0, 0, 0, 0, 0}.cross(vec_7i{0, 1, 0, 0, 0, 0, 0})
              == vec_7i{0, 0, 0, 1, 0, 0, 0});
static_assert(std::same_as<decltype(add(vec_3i{}, vec_3f{})), vec_3f>);
static_assert(vec_2i{std::numeric_limits<int>::min(), 0}.norm_1()
              == -double(std::numeric_limits<int>::min()));

void check_vectors() {
    const vec_7i a{1, -2, 0, 3, 4, 1, 0}, b{0, 5, 1, 2, -3, 2, 5};
    const auto c = cross(a, b);
    assert(c == -cross(b, a));
    assert(dot(c, a) == 0 && dot(c, b) == 0);

    basic_vec<double> dynamic(inplace_dynamic_fill, 2, 2);
    dynamic[1] = 0;
    const auto moved = std::move(dynamic);
    assert(moved.size() == 2 && moved.normalized()[0] == 1);
    const auto v = vec_2d{3, 4}.normalized();
    assert(gold::almost_equal(v.norm(), 1.0));

    const double max = std::numeric_limits<double>::max();
    assert(std::isfinite(vec_2d{max / 2, max / 2}.norm()));
    const auto nonfinite = vec_3d{std::numeric_limits<double>::infinity(),
                                std::numeric_limits<double>::quiet_NaN(), 0};
    assert(std::isinf(nonfinite.norm()));
    assert(std::isnan(nonfinite.norm_inf()));
}

constexpr bool products() {
    const basic_mat<int, 2, 3> a{1, 2, 3, 4, 5, 6};
    const basic_mat<float, 3, 2> b{1, 2, 3, 4, 5, 6};
    const auto c = multiply(a, b);
    static_assert(std::same_as<decltype(c), const mat_2x2f>);
    auto square = mat_2x2i{1, 2, 3, 4};
    square *= square;
    auto d = a;
    d += a;
    d -= a;
    d *= 2;
    return c == mat_2x2f{22, 28, 49, 64} && a * vec_3i{1, 2, 3} == vec_2i{14, 32}
        && square == mat_2x2i{7, 10, 15, 22} && d == 2 * a
        && transposed(a)[1, 0] == 2 && !a.is_invertible();
}
static_assert(products());
static_assert(mat_3x3i{0, 1, 0, 1, 0, 0, 2, 3, 1}.determinant() == -1);
static_assert(mat_3x3i{2, 3, 4, 0, -3, 5, 0, 0, 4}.determinant() == -24);
using I = gold::int128_t;
static_assert(basic_mat<I, 2, 2>{I(1) << 90, 0, 0, 2}.determinant() == (I(1) << 91));

constexpr mat_2x2d singular{0, 1, 0, 2};
static_assert(!singular.is_invertible() && singular.rank() == 1);
static_assert(singular.row_echelon()[1, 1] == 0);
static_assert(singular.reduced_row_echelon()[0, 1] == 1);

void check_matrices() {
    constexpr mat_2x2d a{0, 2, 1, 3};
    const auto x = solve(a, vec_2d{4, 7});
    assert((x == vec_2d{1, 2}));
    const auto rhs = mat_2x2d{4, 2, 7, 3};
    assert(a * solve(a, rhs) == rhs);
    const auto identity = a * inversed(a);
    for (std::size_t i = 0; i < 2; ++i)
        for (std::size_t j = 0; j < 2; ++j)
            assert(gold::almost_equal(identity[i, j], double(i == j), {1e-14, 0.0}));

    constexpr mat_2x2d small_pivot{1, 0, 0, 1e-8};
    for (double cutoff : {0.0, 1e-8, 1e-6})
        assert(small_pivot.is_invertible(cutoff) == (small_pivot.rank(cutoff) == 2));

    const mat_2x2i upper{1, 3, 0, 2};
    assert(upper.is_triangularizable() && upper.is_diagonalizable());
    assert((upper.is_similar(mat_2x2i{2, 0, 0, 1})));

    basic_mat<double> dynamic(inplace_dynamic_fill, 2, 2, 0.);
    dynamic[0, 1] = 2;
    dynamic[1, 0] = 3;
    dynamic *= dynamic;
    assert((dynamic[0, 0] == 6 && dynamic[1, 1] == 6 && dynamic.is_diagonal()));
}

} // namespace

int main() {
    check_vectors();
    check_matrices();
}
