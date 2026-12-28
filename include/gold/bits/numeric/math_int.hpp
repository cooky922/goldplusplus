// <gold/bits/numeric/math_int.hpp> - gold++ library

// Copyright (C) [ 2024 - 2026 ] - present Desmond Gold

// note: internal header

#pragma once
#ifndef __GOLD_BITS_NUMERIC_MATH_INT_HPP
#define __GOLD_BITS_NUMERIC_MATH_INT_HPP

#include <bit>
#include <numeric>
#include <bits/stl_algobase.h>
#include <utility>
#include <gold/basic_types>
#include <gold/bits/casts.hpp>
#include <gold/bits/numeric/integer.hpp>

// Integer Math Functions

namespace gold::math {

    /// math::midpoint
    // Returns the floor of the arithmetic mean, including for negative inputs.
    template <__numeric::integer_scalar T>
    constexpr T midpoint(T a, __numeric::integer_scalar auto other) noexcept {
        const T b = static_cast<T>(other);
        return (a & b) + ((a ^ b) >> 1);
    }

    /// math::signum
    template <__numeric::integer_scalar T>
    constexpr int signum(T a) noexcept {
        return (T(0) < a) - (a < T(0));
    }

    /// math::power
    // Integer exponentiation by squaring. Signed intermediates must be representable.
    // Unsigned results are computed modulo 2 to the width of T.
    template <__numeric::integer_scalar T>
    constexpr T power(T base, __numeric::integer_scalar auto exponent) noexcept
        pre(exponent >= 0 && !__builtin_add_overflow_p(exponent, 0, std::size_t{}))
    {
        auto expo = static_cast<std::size_t>(exponent);
        T result = 1;
        while (expo) {
            if (expo & 1) {
                if constexpr (std::is_signed_v<T>)
                    result = __numeric::checked_multiply(result, base);
                else
                    __builtin_mul_overflow(result, base, &result);
            }
            expo >>= 1;
            if (!expo) break;
            if constexpr (std::is_signed_v<T>)
                base = __numeric::checked_multiply(base, base);
            else
                __builtin_mul_overflow(base, base, &base);
        }
        return result;
    }

    /// math::log_2
    // Returns floor(log2(x)).
    template <__numeric::integer_scalar T>
    constexpr T log_2(T x) noexcept
        pre(x > 0)
    {
        return static_cast<T>(std::bit_width(gold::to_unsigned(x)) - 1);
    }

    namespace __math {

        // integer_root
        // - Return the floor of the square or cube root of an unsigned magnitude
        // - Compare by division, keeping every intermediate representable
        // - time complexity: O(log n)
        // - space complexity: O(1)
        template <int Degree, __numeric::unsigned_integer_scalar U>
        constexpr U integer_root(U n) noexcept {
            if (n <= 1) return n;
            const auto bits = std::bit_width(n);
            U lo = 1;
            U hi = U(1) << ((bits + Degree - 1) / Degree);
            while (lo + 1 < hi) {
                const U mid = lo + (hi - lo) / 2;
                U bound = n / mid;
                if constexpr (Degree == 3) bound /= mid;
                if (mid <= bound)
                    lo = mid;
                else
                    hi = mid;
            }
            return lo;
        }

    } // namespace __math

    /// math::square_root
    // Returns the floored root.
    template <__numeric::integer_scalar T>
    constexpr T square_root(const T x) noexcept
        pre(x >= 0)
        post(root: root == 0 ? x == 0 : root <= x / root && root + 1 > x / (root + 1))
    {
        return static_cast<T>(__math::integer_root<2>(gold::to_unsigned(x)));
    }

    /// math::cube_root
    // Returns the real cube root rounded towards zero.
    template <__numeric::integer_scalar T>
    constexpr T cube_root(T x) noexcept {
        const auto root = static_cast<T>(__math::integer_root<3>(__numeric::unsigned_magnitude(x)));
        return x < 0 ? -root : root;
    }

    /// math::is_perfect_square
    template <__numeric::unsigned_integer_scalar T>
    constexpr bool is_perfect_square(T n) noexcept {
        const T root = square_root(n);
        return root * root == n;
    }

    /// math::factorial
    // Requires n! to be representable in T.
    template <__numeric::unsigned_integer_scalar T = gold::uint64_t>
    constexpr T factorial(T n) noexcept {
        T result = 1;
        for (; n > 1; --n)
            result = __numeric::checked_multiply(result, n);
        return result;
    }

    /// math::permutation
    // Returns zero for k > n. Requires the result to fit in T.
    template <__numeric::unsigned_integer_scalar T = gold::uint64_t>
    constexpr T permutation(T n, __numeric::integer_scalar auto count) noexcept {
        if (count < 0 || __builtin_add_overflow_p(count, 0, T{})) return 0;
        T k = static_cast<T>(count);
        if (k > n) return 0;
        T result = 1;
        for (; k > 0; --k, --n)
            result = __numeric::checked_multiply(result, n);
        return result;
    }

    /// math::combination
    // Returns zero for k > n. Requires the result to fit in T.
    template <__numeric::unsigned_integer_scalar T = gold::uint64_t>
    constexpr T combination(T n, __numeric::integer_scalar auto count) noexcept {
        if (count < 0 || __builtin_add_overflow_p(count, 0, T{})) return 0;
        T k = static_cast<T>(count);
        if (k > n) return 0;
        k = std::min(k, T(n - k));
        T result = 1;
        for (T i = 1; i <= k; ++i) {
            T numerator = n - k + i;
            const T divisor = std::gcd(numerator, i);
            numerator /= divisor;
            // After cancellation, the remaining denominator divides the previous result.
            result = __numeric::checked_multiply(T(result / (i / divisor)), numerator);
        }
        return result;
    }

    /// math::binomial_coeff
    template <__numeric::unsigned_integer_scalar T = gold::uint64_t>
    constexpr T binomial_coeff(T n, __numeric::integer_scalar auto count) noexcept {
        return combination(n, count);
    }

    /// math::digit_count
    // Counts decimal digits of the magnitude, including one digit for zero.
    template <__numeric::integer_scalar T>
    constexpr T digit_count(T a) noexcept {
        auto magnitude = __numeric::unsigned_magnitude(a);
        T count = 1;
        while (magnitude >= 10) {
            magnitude /= 10;
            ++count;
        }
        return count;
    }

    /// math::first_prime_factor
    template <__numeric::unsigned_integer_scalar T>
    constexpr T first_prime_factor(T n) noexcept {
        T result = 2;
        while (true) {
            if (n % result == 0)
                return result;
            ++result;
        }
        __builtin_unreachable();
    }

    /// math::is_prime
    template <__numeric::unsigned_integer_scalar T>
    constexpr bool is_prime(T n) {
        return n >= 2 && first_prime_factor(n) == n;
    }

    /// math::next_prime
    template <__numeric::unsigned_integer_scalar T>
    constexpr T next_prime(T n) {
        ++n;
        while (!is_prime(n))
            ++n;
        return n;
    }

    /// math::prev_prime
    template <__numeric::unsigned_integer_scalar T>
    constexpr T prev_prime(T n) {
        if (n <= 2)
            return n;
        --n;
        while (n > 2 && !is_prime(n))
            --n;
        return n;
    }

    /// math::are_co_prime
    template <__numeric::unsigned_integer_scalar T>
    constexpr bool are_co_prime(T a, __numeric::integer_scalar auto other) {
        const T b = static_cast<T>(other);
        return std::gcd(a, b) == 1;
    }

    /// math::euler_phi
    template <__numeric::unsigned_integer_scalar T>
    constexpr T euler_phi(T n) {
        T result = n;
        for (T p = 2; p * p <= n; ++p) {
            if (n % p == 0) {
                while (n % p == 0)
                    n /= p;
                result -= result / p;
            }
        }
        if (n > 1)
            result -= result / n;
        return result;
    }

    /// math::extended_gcd_result
    template <__numeric::signed_integer_scalar T>
    struct extended_gcd_result {
        T g;
        T x;
        T y;
    };

    /// math::extended_gcd
    // given the equation 'ax + by = gcd(a, b)',
    // find a pair (x, y) that will satisfy the equation above
    template <__numeric::signed_integer_scalar T>
    constexpr extended_gcd_result<T> extended_gcd(T a, __numeric::integer_scalar auto other) {
        T b = static_cast<T>(other);
        T old_x = 1;
        T old_y = 0;
        T curr_x = 0;
        T curr_y = 1;
        while (b != 0) {
            T quo = a / b;
            T rem = a % b;
            a = b;
            b = rem;
            old_x = std::exchange(curr_x, old_x - quo * curr_x);
            old_y = std::exchange(curr_y, old_y - quo * curr_y);
        }
        return {a, old_x, old_y};
    }

    /// math::mod_residue
    // get the remainder, which is always positive.
    // an operator '%' isn't suited for negative numbers
    template <__numeric::integer_scalar T>
    constexpr T mod_residue(T a, __numeric::integer_scalar auto modulus) {
        const T n = static_cast<T>(modulus);
        return (a % n + n) % n;
    }

    /// math::mod_mul
    // solve ab (mod n)
    template <__numeric::signed_integer_scalar T>
    constexpr T mod_mul(T a, __numeric::integer_scalar auto other, __numeric::integer_scalar auto modulus) {
        const T n = static_cast<T>(modulus);
        const T b = static_cast<T>(other);
        const T ar = mod_residue(a, n);
        const T br = mod_residue(b, n);
        return mod_residue(ar * br, n);
    }

    /// math::mod_inv
    // find a^-1 (mod n) [Modular Inverse]
    template <__numeric::signed_integer_scalar T>
    constexpr T mod_inv(T a, __numeric::integer_scalar auto modulus) {
        const T n = static_cast<T>(modulus);
        a = mod_residue(a, n);
        using U = std::make_unsigned_t<T>;
        contract_assert(are_co_prime(U(a), n));
        const auto [_, inv, _] = extended_gcd(a, n);
        return mod_residue(inv, n);
    }

    /// math::mod_div
    // find a/b (mod n)
    template <__numeric::signed_integer_scalar T>
    constexpr T mod_div(T a, __numeric::integer_scalar auto other, __numeric::integer_scalar auto modulus) {
        return mod_mul(a, mod_inv(static_cast<T>(other), modulus), modulus);
    }

    /// math::mod_pow
    // find a^b (mod n) [Modular Exponentiation]
    template <__numeric::signed_integer_scalar T>
    constexpr T mod_pow(T a, __numeric::integer_scalar auto other, __numeric::integer_scalar auto modulus) {
        const T n = static_cast<T>(modulus);
        T b = static_cast<T>(other);
        if (n == 1)
            return 0;
        a = mod_residue(a, n);
        if (b < 0)
            return mod_pow(mod_inv(a, n), -b, n);
        T result = 1;
        while (b > 0) {
            if (b & 1 == 1)
                result = (result * a) % n;
            b >>= 1;
            a = (a * a) % n;
        }
        return result;
    }

} // namespace gold::math

#endif // __GOLD_BITS_NUMERIC_MATH_INT_HPP
