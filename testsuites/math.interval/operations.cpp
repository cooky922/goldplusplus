#include <gold/math>
#include <gold/numeric>
#include <gold/basic_types>
#include <cassert>
#include <limits>

using namespace gold::math;

template <typename I>
concept clampable = requires(I i) { clamp(1, i); };

template <typename T, typename I>
concept wrappable = requires(T x, I i) { wrap(x, i); };

static_assert(wrappable<int, closed_interval<int>> && !wrappable<double, closed_interval<int>>);
static_assert(clampable<closed_interval<int>> && !clampable<open_interval<int>>);
static_assert(!is_empty(closed_interval{1, 1}) && is_singleton(closed_interval{1, 1}));
static_assert(is_empty(open_interval{1, 1}) && is_empty(closed_interval{2, 1}));
static_assert(is_empty(left_open_interval{0, 0}) && is_empty(interval<int>{}));
static_assert(contains(left_open_interval{0, 1}, 0.125));
static_assert(!contains(left_open_interval{0, 1}, 0u));
static_assert(!contains(closed_interval{0u, 2u}, -1));
static_assert(contains(closed_interval{0u, 2u}, right_open_interval{0, 2}));
static_assert(contains(open_interval{0, 2}, closed_interval{1, 1}));
static_assert(contains(open_interval{1, 1}, closed_interval{2, 1}));
static_assert(!contains(open_interval{0, 2}, closed_interval{0, 2}));
static_assert(disjoint(closed_interval{0, 1}, left_open_interval{1, 2}));
static_assert(overlaps(closed_interval{0, 1}, right_open_interval{1, 2}));

constexpr auto contact = intersection(closed_interval{0, 1}, right_open_interval{1, 2});
static_assert(contains(contact, 1) && is_singleton(contact));
constexpr auto middle = intersection(left_open_interval{-1, 3}, open_interval{0u, 3u});
static_assert(middle.first == 0 && !middle.first_closed && !middle.last_closed);
constexpr auto combined = hull(open_interval{-1.0, 4.0}, closed_interval{0, 4});
static_assert(combined.first == -1 && !combined.first_closed && combined.last_closed);
static_assert(contains(hull(open_interval{0, 1}, open_interval{2, 3}), 1.5));
static_assert(is_empty(intersection(open_interval{1, 2}, open_interval{2, 3})));
static_assert(is_empty(hull(open_interval{1, 1}, closed_interval{10, 9})));
static_assert(contains(hull(open_interval{1, 1}, closed_interval{5, 5}), 5));

using I = gold::int128_t;
using U = gold::uint128_t;
constexpr auto imin = std::numeric_limits<I>::min(), imax = std::numeric_limits<I>::max();
constexpr auto umax = std::numeric_limits<U>::max();
constexpr auto largest = std::numeric_limits<long double>::max();
static_assert(!contains(closed_interval{imax, imax}, static_cast<long double>(imax)));
static_assert(contains(closed_interval{U(0), umax}, imax));
static_assert(!contains(closed_interval{-1.L, 0.L}, 1u));
static_assert(midpoint(closed_interval{imin, imax}) == -1);
static_assert(midpoint(open_interval{-largest, largest}) == 0.L);
static_assert(clamp(1u, closed_interval{-3, -1}) == -1);
static_assert(clamp(7.5, closed_interval{1, 4}) == 4);
static_assert(wrap(-1, closed_interval{0, 10}) == 9);
static_assert(wrap(21, closed_interval{0, 10}) == 1);
static_assert(wrap(10, right_open_interval{0, 10}) == 0);
static_assert(wrap(imax, closed_interval{imin, imax}) == imin);
static_assert(wrap(U(0), closed_interval{U(3), umax}) == umax - 3);
static_assert(wrap(-0.5, open_interval{0.0, 2.0}) == 1.5);
static_assert(wrap(largest, closed_interval{-largest, largest / 2}) == -largest / 2);

int main() {
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto inf = std::numeric_limits<double>::infinity();
    assert(is_empty(closed_interval{0., inf}));
    assert(!contains(closed_interval{0, 2}, nan));
    assert(clamp(inf, closed_interval{0., 1.}) == 1.);
    assert(wrap(-std::numeric_limits<double>::denorm_min(), closed_interval{0., 1.}) < 1.);
}
