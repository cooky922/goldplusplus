#include <gold/tuples>
#include <array>
#include <memory>

// test type 1
struct EmptyLike {};

template <>
struct gold::tuples::tuple_size<EmptyLike> {
    static constexpr std::size_t value = 0;
};

static_assert(gold::tuples::tuple_like<EmptyLike>);
static_assert(gold::tuples::empty_like<EmptyLike>);

// test type 2
struct A {
    char c;
    template <std::size_t I>
        requires (I == 0)
    friend constexpr bool get(A) noexcept { return true; }
};

template <>
struct gold::tuples::tuple_size<A> {
    static constexpr std::size_t value = 1;
};

template <std::size_t I>
struct gold::tuples::tuple_element<I, A> {
    using type = bool;
};

static_assert(gold::tuples::tuple_like<A>);
static_assert(gold::tuples::single_like<A>);
static_assert(gold::tuples::tuple_size_v<A> == 1);

// test type 3
struct B {
    template <std::size_t>
    constexpr char get() const noexcept { return ':'; }
};

template <>
struct gold::tuples::tuple_size<B> {
    static constexpr std::size_t value = 3;
};

template <std::size_t I>
struct gold::tuples::tuple_element<I, B> {
    using type = char;
};

static_assert(gold::tuples::tuple_like<B>);
static_assert(gold::tuples::tuple_like_for_size<B, 3>);

int main() {
    static_assert(^^decltype(gold::tuples::concat()) == ^^std::tuple<>);
    // previously error:
    static_assert(^^decltype(gold::tuples::concat(std::tuple(), std::array<int, 0>())) == ^^std::tuple<>);
    static_assert(^^decltype(gold::tuples::concat(std::tuple{}, EmptyLike{}, EmptyLike{})) == ^^std::tuple<>);
    static_assert(^^decltype(gold::tuples::concat(std::tuple{})) == ^^std::tuple<>);
    static_assert(^^decltype(gold::tuples::concat(A{}, B{}, A{})) == ^^std::tuple<bool, char, char, char, bool>);
    static_assert(^^decltype(gold::tuples::concat(std::declval<std::tuple<int>>(), std::declval<std::tuple<double&>>())) == ^^std::tuple<int, double&>);

    consteval {
        std::tuple<std::unique_ptr<int>> src {std::make_unique<int>(42)};
        auto out = gold::tuples::concat(std::tuple{}, A{}, std::move(src), A{});
    }
}
