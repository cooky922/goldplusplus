#include <gold/numeric>
#include <gold/basic_types>
#include <limits>
#include <cassert>

template <typename T, typename U = T>
concept divides = requires(T x, U y) { gold::div_rem_to_zero(x, y); };

static_assert(divides<int> && divides<unsigned char> && divides<gold::int128_t>);
static_assert(!divides<bool> && !divides<char> && !divides<double> && !divides<int, unsigned>);
static_assert(std::is_aggregate_v<gold::div_result<int>>);
static_assert(std::is_trivially_copyable_v<gold::div_result<int>>);
static_assert(noexcept(gold::div_to_zero(1, 2)));
static_assert(std::same_as<decltype(gold::div_away_zero(1u, 2u)), unsigned>);

constexpr bool structured_binding_test() {
    const auto [q, r] = gold::div_rem_to_neg_inf(-7, 2);
    return gold::div_result{q, r} == gold::div_result{-4, 1};
}
static_assert(structured_binding_test());
static_assert(gold::div_rem_to_pos_inf(std::numeric_limits<int>::max(), 2)
              == gold::div_result{1073741824, -1});
static_assert(gold::div_rem_to_neg_inf(1, std::numeric_limits<int>::min())
              == gold::div_result{-1, 1 + std::numeric_limits<int>::min()});

using I = gold::int128_t;
using U = gold::uint128_t;
constexpr I imin = std::numeric_limits<I>::min();
constexpr U umax = std::numeric_limits<U>::max();
static_assert(gold::div_rem_euclid(I(-1), imin) == gold::div_result{I(1), std::numeric_limits<I>::max()});
static_assert(gold::rem_euclid(I(-1), imin) == std::numeric_limits<I>::max());
static_assert(gold::div_rem_to_pos_inf(umax, U(2)) == gold::div_result{U(1) << 127, umax});
static_assert(gold::div_ties_to_even(umax, U(2)) == U(1) << 127);
static_assert(gold::div_ties_to_odd(umax, U(2)) == (U(1) << 127) - 1);

int main() {}
