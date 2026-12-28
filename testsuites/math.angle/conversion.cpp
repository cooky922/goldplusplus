#include <gold/numeric>
#include <gold/math>
#include <gold/basic_types>
#include <cassert>
#include <cmath>
#include <limits>

using namespace gold::math;

template <typename T>
concept converts_angle = requires(T x) { to_radians(x); };

static_assert(!converts_angle<bool> && !converts_angle<const char*>);
static_assert(std::same_as<decltype(to_radians(gold::int128_t(180))), double>);
static_assert(std::same_as<decltype(to_degrees(1.f)), float>);
static_assert(std::same_as<decltype(turns_to_radians(1.L)), long double>);
static_assert(noexcept(degrees_to_turns(30)));
static_assert(to_radians(0) == 0.0);
static_assert(gold::almost_equal(to_radians(90), std::numbers::pi / 2));
static_assert(gold::almost_equal(to_radians(180), std::numbers::pi));
static_assert(gold::almost_equal(to_radians(270), 1.5 * std::numbers::pi));
static_assert(gold::almost_equal(to_radians(360), gold::numbers::tau));
static_assert(gold::almost_equal(to_degrees(-std::numbers::pi_v<float>), -180.f));
static_assert(turns_to_degrees(-2.5) == -900.0);
static_assert(degrees_to_turns(900) == 2.5);
static_assert(radians_to_turns(gold::numbers::tau_v<long double>) == 1.L);
static_assert(turns_to_radians(0.5) == std::numbers::pi);
static_assert(gold::almost_equal(to_degrees(to_radians(-750.L)), -750.L));

int main() {
    assert(std::signbit(to_radians(-0.0)));
    assert(std::signbit(to_degrees(-0.0f)));
    assert(std::signbit(turns_to_radians(-0.L)));
    assert(std::signbit(radians_to_turns(-0.0)));
    assert(std::signbit(degrees_to_turns(-0.0)));
    assert(std::signbit(turns_to_degrees(-0.0)));
    const double largest = std::numeric_limits<double>::max();
    assert(std::isfinite(to_radians(largest)));
    assert(std::isfinite(radians_to_turns(largest)));
    assert(std::isfinite(degrees_to_turns(largest)));
    assert(std::isfinite(to_degrees(largest / 64)));
    assert(std::isfinite(turns_to_radians(largest / 8)));
    assert(std::isfinite(turns_to_degrees(largest / 512)));
}
