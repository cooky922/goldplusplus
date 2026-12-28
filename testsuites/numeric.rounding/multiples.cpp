#include <gold/numeric>
#include <gold/basic_types>
#include <cassert>
#include <limits>

using namespace gold;
using I = gold::int128_t;
using U = gold::uint128_t;
constexpr I imin = std::numeric_limits<I>::min();

static_assert(floor_to_multiple(-7, -3) == -9);
static_assert(ceil_to_multiple(-7, -3) == -6);
static_assert(floor_to_multiple(7u, 3u) == 6u);
static_assert(ceil_to_multiple(7u, 3u) == 9u);
static_assert(round_to_multiple(7, 3) == 6);
static_assert(round_to_multiple(8, 3) == 9);
static_assert(round_to_multiple(-5, -2) == -6 && round_to_multiple(5, -2) == 6);
static_assert(round_to_multiple(-6, 2) == -6 && round_to_multiple(0, 2) == 0);
static_assert(floor_to_multiple(I(-1), imin) == imin);
static_assert(ceil_to_multiple(I(-1), imin) == 0);
static_assert(round_to_multiple(imin / 2, imin) == imin);
static_assert(ceil_to_multiple(imin, I(-1)) == imin);
static_assert(floor_to_multiple(std::numeric_limits<U>::max(), U(2))
              == std::numeric_limits<U>::max() - 1);

int main() {}
