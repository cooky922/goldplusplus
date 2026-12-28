#include <gold/math>
#include <gold/basic_types>
#include <array>
#include <cassert>
#include <cmath>
#include <limits>
#include <ranges>
#include <sstream>

using namespace gold::math;

constexpr std::array<int, 0> empty{};
constexpr std::array values{2, 3};
constexpr std::array single{7};
constexpr std::array large{50000};
static_assert(sum<int>(std::array{2.5, -1.5}) == 1);
static_assert(sum(empty) == 0 && product(empty) == 1 && inner_product(empty, empty) == 0);
static_assert(sum(single) == 7 && product(single) == 7);
static_assert(sum(values) == 5 && product(values) == 6);
static_assert(sum<const std::array<int, 2>&, double>(values) == 5.0);
static_assert(product<double>(values) == 6.0);
static_assert(inner_product<const std::array<int, 2>&>(values, values) == 13);
static_assert(inner_product<double>(large, large) == 2500000000.0);
static_assert(inner_product<gold::int128_t>(large, large) == 2500000000LL);
static_assert(std::same_as<decltype(sum<gold::int128_t>(values)), gold::int128_t>);
static_assert(inner_product(values, std::array{0.5, 2.0}) == 7.0);

int main() {
    const auto inf = std::numeric_limits<double>::infinity();
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    assert(std::isnan(product(std::array{0.0, inf})));
    assert(std::isnan(product(std::array{0.0, nan})));
    assert(std::signbit(product(std::array{0.0, -1.0})));
    assert(!std::signbit(product(std::array{-0.0, -1.0})));

    std::istringstream x("1 2"), y("3 4"), z("5");
    assert(inner_product(std::views::istream<int>(x), std::views::istream<int>(y)) == 11);
}
