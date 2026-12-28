#include <gold/math>
#include <gold/numeric>
#include <array>
#include <charconv>
#include <cstdlib>
#include <cstdio>
#include <exception>
#include <limits>
#include <ranges>
#include <sstream>
#include <string_view>

namespace math = gold::math;
using I = gold::int128_t;
using U = gold::uint128_t;

namespace {

constexpr auto imin = std::numeric_limits<I>::min();
constexpr auto imax = std::numeric_limits<I>::max();
constexpr auto umax = std::numeric_limits<U>::max();
constexpr auto largest_real = std::numeric_limits<long double>::max();
constexpr auto nan = std::numeric_limits<double>::quiet_NaN();

template <typename T>
T runtime_value(T value) {
    const volatile T input = value;
    return input;
}

using Test = void(*)();
constexpr Test violations[]{
    [] { (void)gold::div_to_zero(1, runtime_value(0)); },
    [] { (void)gold::div_rem_euclid(runtime_value(imin), I(-1)); },
    [] { (void)gold::div_to_zero(runtime_value(static_cast<signed char>(-128)), static_cast<signed char>(-1)); },
    [] { (void)gold::floor_to_multiple(1, runtime_value(0)); },
    [] { (void)gold::ceil_to_multiple(runtime_value(std::numeric_limits<int>::max()), 2); },
    [] { (void)gold::floor_to_multiple(runtime_value(imin), I(3)); },
    [] { (void)gold::round_to_multiple(runtime_value(umax), U(2)); },
    [] { (void)gold::round_to_multiple(runtime_value(-(imin / 2)), imin); },
    [] { (void)gold::almost_equal(1.F, 2.F, {runtime_value(-1.F), 0.F}); },
    [] { (void)gold::definitely_greater(1.0, 2.0, {0.0, runtime_value(std::numeric_limits<double>::infinity())}); },
    [] { (void)gold::almost_zero(2.L, {runtime_value(std::numeric_limits<long double>::quiet_NaN()), 0.L}); },
    [] { (void)math::factorial(runtime_value(std::numeric_limits<unsigned>::max())); },
    [] { (void)math::factorial(runtime_value(std::numeric_limits<unsigned char>::max())); },
    [] { (void)math::permutation(runtime_value(256u), 10); },
    [] { (void)math::combination(runtime_value(100u), 50); },
    [] { (void)math::power(runtime_value(2), 31); },
    [] { (void)math::log_2(runtime_value(0u)); },
    [] { (void)math::square_root(runtime_value(-1)); },
    [] { (void)math::inner_product(std::array{runtime_value(50000)}, std::array{50000, 1}); },
    [] {
        std::istringstream input("5");
        (void)math::inner_product(std::array{2, 3}, std::views::istream<int>(input));
    },
    [] { (void)math::closed_interval{runtime_value(imin), imax}.length(); },
    [] { (void)math::closed_interval{runtime_value(-largest_real), largest_real}.length(); },
    [] { (void)static_cast<math::closed_interval<unsigned>>(math::closed_interval{runtime_value(-1), 2}); },
    [] { (void)static_cast<math::closed_interval<I>>(math::closed_interval{0.L, runtime_value(largest_real)}); },
    [] { (void)math::normalize_value(1, math::closed_interval{runtime_value(1), 1}); },
    [] { (void)math::normalize_value(1, math::closed_interval{runtime_value(2), 1}); },
    [] { (void)math::transmute_value(runtime_value(-1), math::closed_interval{0, 1}, math::closed_interval{0u, 1u}); },
    [] { (void)math::hull(math::closed_interval{I(-1), I(0)}, math::closed_interval{U(0), runtime_value(umax)}); },
    [] { (void)math::clamp(runtime_value(nan), math::closed_interval{0, 1}); },
    [] { (void)math::wrap(1, math::open_interval{runtime_value(1), 1}); },
    [] { (void)math::sum<int>(std::array{runtime_value(1e30)}); },
    [] { (void)math::power(2, runtime_value(-1)); }
};

} // namespace

// A selected case exits 42 through the terminating contract handler.
int main(int argc, char** argv) {
    if (argc == 1) return 0;
    const std::string_view argument = argv[1];
    if (argument == "--list") {
        for (std::size_t i = 0; i < std::size(violations); ++i)
            std::printf("%zu ", i);
        return 0;
    }

    std::size_t case_index{};
    const auto end = argument.data() + argument.size();
    const auto [ptr, error] = std::from_chars(argument.data(), end, case_index);
    if (error != std::errc{} || ptr != end || case_index >= std::size(violations))
        return 2;

    std::set_terminate([] { std::_Exit(42); });
    violations[case_index]();
    return 1;
}
