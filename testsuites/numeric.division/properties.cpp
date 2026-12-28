#include <gold/numeric>
#include <gold/basic_types>
#include <array>
#include <cassert>
#include <limits>
#include <random>

using W = gold::int128_t;

template <typename T>
void verify(T x, T y) {
    const W a = x, b = y;
    const W magnitude = b < 0 ? -b : b;
    // Compute floor/the upper neighbor using a positive denominator and a wide oracle.
    const W numerator = b < 0 ? -a : a;
    const W floor = numerator >= 0 ? numerator / magnitude : (numerator + 1) / magnitude - 1;
    const W distance = numerator - floor * magnitude;
    const W ceil = floor + (distance != 0);
    const W toward = numerator < 0 ? ceil : floor;
    const W away = numerator < 0 ? floor : ceil;
    const auto nearest = [&](W tie) { return 2 * distance < magnitude ? floor
                                            : 2 * distance > magnitude ? ceil : tie; };
    const std::array expected{
        toward, away, ceil, floor, b < 0 ? ceil : floor,
        nearest(toward), nearest(away), nearest(ceil), nearest(floor),
        nearest(floor % 2 == 0 ? floor : ceil), nearest(floor % 2 != 0 ? floor : ceil)
    };
    const std::array quotients{
        gold::div_to_zero(x, y),
        gold::div_away_zero(x, y),
        gold::div_to_pos_inf(x, y),
        gold::div_to_neg_inf(x, y),
        gold::div_euclid(x, y),
        gold::div_ties_to_zero(x, y),
        gold::div_ties_away_zero(x, y),
        gold::div_ties_to_pos_inf(x, y),
        gold::div_ties_to_neg_inf(x, y),
        gold::div_ties_to_even(x, y),
        gold::div_ties_to_odd(x, y)
    };
    const std::array results{
        gold::div_rem_to_zero(x, y),
        gold::div_rem_away_zero(x, y),
        gold::div_rem_to_pos_inf(x, y),
        gold::div_rem_to_neg_inf(x, y),
        gold::div_rem_euclid(x, y),
        gold::div_rem_ties_to_zero(x, y),
        gold::div_rem_ties_away_zero(x, y),
        gold::div_rem_ties_to_pos_inf(x, y),
        gold::div_rem_ties_to_neg_inf(x, y),
        gold::div_rem_ties_to_even(x, y),
        gold::div_rem_ties_to_odd(x, y)
    };
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const W remainder = a - expected[i] * b;
        assert(quotients[i] == expected[i]);
        assert(results[i].quotient == expected[i]);
        assert(results[i].remainder == static_cast<T>(remainder));
    }
    const W euclid = gold::rem_euclid(x, y);
    assert(euclid >= 0 && euclid < magnitude);
    assert(a == W(quotients[4]) * b + euclid);
}

template <typename T>
void exhaustive() {
    constexpr int lo = std::numeric_limits<T>::min(), hi = std::numeric_limits<T>::max();
    for (int x = lo; x <= hi; ++x)
        for (int y = lo; y <= hi; ++y)
            if (y && !(x == lo && y == -1))
                verify(T(x), T(y));
}

template <typename T>
void randomized(std::mt19937_64& rng) {
    for (int i = 0; i != 10000; ++i) {
        const T x = static_cast<T>(rng());
        const T y = i % 2 ? static_cast<T>(rng()) : static_cast<T>(rng() % 1024 - 512);
        if (y && !(std::is_signed_v<T> && x == std::numeric_limits<T>::min() && y == T(-1)))
            verify(x, y);
    }
    verify(std::numeric_limits<T>::max(), T(2));
    verify(std::numeric_limits<T>::min(), T(2));
}

int main() {
    exhaustive<signed char>();
    exhaustive<unsigned char>();
    std::mt19937_64 rng(271828);
    randomized<gold::int32_t>(rng);
    randomized<gold::uint32_t>(rng);
    randomized<gold::int64_t>(rng);
    randomized<gold::uint64_t>(rng);
}
