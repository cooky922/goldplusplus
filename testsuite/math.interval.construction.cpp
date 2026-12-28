#include <gold/math>
#include <gold/basic_types>
#include <cassert>
#include <limits>

using namespace gold::math;
using I = gold::int128_t;
using U = gold::uint128_t;

constexpr auto min = std::numeric_limits<I>::min();
constexpr auto max = std::numeric_limits<I>::max();
constexpr auto umax = std::numeric_limits<U>::max();
constexpr auto largest_real = std::numeric_limits<long double>::max();
constexpr closed_interval signed_range{min, max};
constexpr closed_interval unsigned_range{U(0), umax};

static_assert(closed_interval{1, 1}.includes(1));
static_assert(!open_interval{1, 1}.includes(1));
static_assert(left_open_interval{1, 2}.includes(2));
static_assert(right_open_interval{1, 2}.includes(1));
static_assert(closed_interval{9u, 2u}.length() == 0);
static_assert(open_interval{3, 3}.length() == 0);
static_assert(normalize_value(max - 1, closed_interval{max - 2, max}) == 0.5);
static_assert(normalize_value(0.L, closed_interval{-largest_real, largest_real}) == 0.5);
static_assert(transmute_value(U(umax - 1), unsigned_range, unsigned_range) == umax - 1);
static_assert(transmute_value(I(0), signed_range, unsigned_range) == U(1) << 127);
static_assert(transmute_value(11, closed_interval{10, 20}, closed_interval{0, 100}) == 10);
static_assert(transmute_value(0, closed_interval{10, 20}, closed_interval{100, 200}) == 0);
static_assert(transmute_value(1.5, closed_interval{1.0, 2.0}, closed_interval{10, 20}) == 15);
static_assert(transmute_value(0, closed_interval{-1, 1}, closed_interval{-largest_real, largest_real}) == 0);

static_assert(transmute_value(0.5, unit_interval, signed_range) == -1);
static_assert(transmute_value(0.5, unit_interval, closed_interval{max - 10, max}) == max - 5);
static_assert(transmute_value(0x1p-100L, closed_interval{0.L, 1.L}, unsigned_range) == (U(1) << 28) - 1);
constexpr auto smallest_real = std::numeric_limits<long double>::denorm_min();
constexpr closed_interval tiny_range{0.L, smallest_real};
static_assert(transmute_value(largest_real, tiny_range, tiny_range) == largest_real);
static_assert(transmute_value(smallest_real, closed_interval{0.L, largest_real},
                              closed_interval{0.L, largest_real}) == smallest_real);

int main() {}
