#include <gold/math>
#include <gold/basic_types>
#include <cassert>
#include <limits>

using namespace gold::math;
using I = gold::int128_t;
using U = gold::uint128_t;

template <typename T>
concept integer_math = requires(T x) {
    midpoint(x, x);
    signum(x);
    power(x, 1);
    log_2(x);
    square_root(x);
    cube_root(x);
    digit_count(x);
};

template <typename T>
concept unsigned_math = requires(T x) {
    factorial(x);
    permutation(x, x);
    combination(x, x);
    is_perfect_square(x);
};

template <typename T>
concept accepts_second_argument = requires(T x) {
    midpoint(0, x);
    power(2, x);
    combination(4u, x);
};

static_assert(accepts_second_argument<int>);
static_assert(!accepts_second_argument<bool> && !accepts_second_argument<char>);
static_assert(integer_math<int> && integer_math<signed char>);
static_assert(unsigned_math<unsigned> && unsigned_math<unsigned char>);
static_assert(!integer_math<bool> && !unsigned_math<bool>);
static_assert(!integer_math<char> && !integer_math<wchar_t> && !integer_math<char8_t>);
static_assert(!integer_math<char16_t> && !integer_math<char32_t> && !integer_math<float>);

static_assert(digit_count(std::numeric_limits<long long>::min()) == 19);
static_assert(digit_count(std::numeric_limits<I>::min()) == 39);
static_assert(digit_count(std::numeric_limits<U>::max()) == 39);
static_assert(digit_count(0) == 1 && digit_count(-10) == 2);
static_assert(factorial(0u) == 1 && factorial(12u) == 479001600);
static_assert(permutation(0u, 0) == 1 && permutation(2u, 3) == 0);
static_assert(combination(10u, -1) == 0);
static_assert(combination(0u, 0) == 1 && combination(49u, 49) == 1);
static_assert(combination(33u, 16) == 1166803110u);
static_assert(combination(33u, 16) == binomial_coeff(33u, 17));
static_assert(combination(static_cast<unsigned char>(10), 5) == 252);
static_assert(midpoint(std::numeric_limits<int>::min(), std::numeric_limits<int>::max()) == -1);
static_assert(signum(-1) == -1 && signum(0u) == 0 && signum(1u) == 1);
static_assert(power(-2, 31) == std::numeric_limits<int>::min());
static_assert(power(2u, 32) == 0);
static_assert(log_2(U(1) << 127) == 127);
static_assert(square_root(std::numeric_limits<U>::max()) == (U(1) << 64) - 1);
static_assert(is_perfect_square(U(1) << 126));
static_assert(!is_perfect_square(std::numeric_limits<U>::max()));
static_assert(cube_root(-28) == -3);
static_assert(cube_root(std::numeric_limits<I>::min()) == I(-5541191377756LL));

int main() {}
