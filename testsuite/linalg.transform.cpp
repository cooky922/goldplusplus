#include <gold/math>
#include <gold/numeric>
#include <gold/linalg>

#include <cassert>

using namespace gold::linalg;

namespace {

constexpr gold::tolerance<double> transform_tolerance{1e-13, 0.0};
constexpr gold::tolerance<double> projection_tolerance{1e-14, 0.0};
static_assert(orthographic(-1.0, 1.0, -1.0, 1.0).is_identity());
static_assert(noexcept(transform_2d{}));

constexpr bool composition_2d() {
    const auto t = transform_2d::translation(3, 4);
    const auto s = transform_2d::scaling(2, 4);
    auto before = t, after = t;
    before.compose_before(s);
    after.compose_after(s);
    const vec_2d x{1, 2};
    return before == t * s && after == s * t
        && before.apply_point(x) == vec_2d{5, 12}
        && after.apply_point(x) == vec_2d{8, 24}
        && t.apply_direction(x) == x
        && before.inversed().apply_point(before.apply_point(x)) == x;
}
static_assert(composition_2d());

void check_composition() {
    const auto rot = transform_3d::rotation_z(gold::math::to_radians(90.0));
    const auto translation = transform_3d::translation(4, 1, 5);
    const auto composed = translation * rot;
    const vec_3d x{2, 0, -1};
    const auto expected = translation.apply_point(rot.apply_point(x));
    assert(gold::almost_zero((composed.apply_point(x) - expected).norm(), transform_tolerance));
    assert(gold::almost_zero((composed.inversed().apply_point(composed.apply_point(x)) - x).norm(), transform_tolerance));
    assert((transform_3d::scaling(2, 3, 4).apply_normal(vec_3d{2, 3, 4}) == vec_3d{1, 1, 1}));
    auto copy = composed;
    copy.translate(1, 0, 0);
    assert(copy != composed && composed.translation_part() == translation.translation_part());
    auto aliased = x;
    composed.apply_point(aliased.get_mdspan(), aliased.get_mdspan());
    assert(gold::almost_zero((aliased - expected).norm(), transform_tolerance));
}

void check_projection() {
    const auto fov = gold::math::to_radians(90.0);
    for (const auto depth : {clip_depth::negative_one_to_one, clip_depth::zero_to_one}) {
        const auto p = perspective(fov, 1., 2., 10., depth);
        const auto o = orthographic(-2., 4., -3., 5., 2., 10., depth);
        const double low = depth == clip_depth::zero_to_one ? 0. : -1.;
        const auto near = p * vec_4d{0., 0., -2., 1.};
        const auto far = p * vec_4d{0., 0., -10., 1.};
        assert(gold::almost_equal(near[2] / near[3], low, projection_tolerance));
        assert(gold::almost_equal(far[2] / far[3], 1.0, projection_tolerance));
        const auto corner = o * vec_4d{4., 5., -10., 1.};
        assert(gold::almost_zero((corner - vec_4d{1., 1., 1., 1.}).norm(), projection_tolerance));
        mat_4x4d out{};
        perspective(fov, 1., 2., 10., depth, out.get_mdspan());
        assert(out == p);
    }
    const auto rect = orthographic(-2., 4., -3., 5.);
    const auto corner = rect * vec_3d{-2., -3., 1.};
    assert(gold::almost_zero((corner - vec_3d{-1., -1., 1.}).norm(), projection_tolerance));
}

} // namespace

int main() {
    check_composition();
    check_projection();
}
