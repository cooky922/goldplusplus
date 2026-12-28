#include <gold/numeric>
#include <cassert>
#include <cmath>
#include <limits>

using namespace gold;

template <typename T>
concept approximate = requires(T x) { almost_equal(x, x); };

static_assert(approximate<float> && approximate<double> && approximate<long double>);
static_assert(!approximate<int>);
static_assert(std::is_aggregate_v<tolerance<double>>);
static_assert(almost_equal(0.1 + 0.2, 0.3));
static_assert(almost_equal(1.0f, 1.0L, tolerance<double>{0, 0}));
static_assert(almost_equal(0.0, -0.0, {0, 0}));
static_assert(!almost_equal(0.0, std::numeric_limits<double>::denorm_min(), {0, 0}));
static_assert(almost_zero(std::numeric_limits<double>::denorm_min()));
static_assert(almost_zero(std::numeric_limits<double>::min()));
static_assert(!almost_zero(1e-10));
static_assert(almost_zero(-2.0, {2, 0}));
static_assert(almost_zero(100.0, {0, 1}));
static_assert(almost_equal(10.0, 11.0, {1.0, 0.0}));
static_assert(almost_equal(15.0, 16.0, {0.0, 0.0625}));
static_assert(almost_equal(15.0f, 16.0f, {0.0f, 0.0625f}));
static_assert(almost_equal(15.0L, 16.0L, {0.0L, 0.0625L}));
static_assert(almost_equal(1.0L, -0.5L, {0.0L, 1.5L}));
static_assert(almost_equal(1.0, 2.0, {0.5, 0.5}));
static_assert(!almost_equal(1.0, 2.0, {0.5, 0.25}));
static_assert(!definitely_less(1.0, 2.0, {1, 0}));
static_assert(definitely_greater(2.0, 1.0, {0, 0}));

template <typename T>
void special_values() {
    const T largest = std::numeric_limits<T>::max();
    const T smallest = std::numeric_limits<T>::denorm_min();
    const T inf = std::numeric_limits<T>::infinity();
    const T nan = std::numeric_limits<T>::quiet_NaN();
    const tolerance<T> zero{0, 0};
    assert(almost_equal(largest, std::nextafter(largest, T(0))));
    assert(!almost_equal(largest, -largest, {largest, T(1.5)}));
    assert(almost_equal(-largest, largest, {0, 2}));
    assert(!almost_equal(largest, -smallest, {largest, 1}));
    assert(almost_equal(-smallest, largest, {0, std::nextafter(T(1), T(2))}));
    assert(almost_equal(smallest, smallest + smallest, {0, T(0.5)}));
    assert(!almost_equal(smallest, smallest + smallest, {0, T(0.25)}));
    assert(almost_equal(inf, inf, zero) && almost_equal(-inf, -inf, zero));
    assert(!almost_equal(-inf, inf) && !almost_equal(largest, inf));
    assert(!almost_equal(nan, nan) && !almost_equal(nan, 0.0));
    assert(!definitely_less(nan, T(0)) && definitely_less(-inf, T(0)));
}

int main() {
    special_values<float>();
    special_values<double>();
    special_values<long double>();
}
