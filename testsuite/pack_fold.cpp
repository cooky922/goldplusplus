#include <concepts>
#include <cstdio>
#include <memory>
#include <utility>
#include <gold/pack>

// 1. The original wrapper copied an owned intermediate from a named lvalue.
// Four operands force multiple transfers on both sides of the fold.
constexpr bool move_only() {
    using ptr = std::unique_ptr<int>;
    auto make = [](int x) { return std::make_unique<int>(x); };
    auto subtract = [](ptr a, ptr b) {
        *a -= *b;
        return a;
    };
    auto l = gold::pack_fold_left(subtract, make(20), make(7), make(4), make(1));
    auto r = gold::pack_fold_right(subtract, make(20), make(7), make(4), make(1));
    return l && r && *l == 8 && *r == 16;
}
static_assert(move_only());

// 2. Invalid calls should make dependent requirements false without hard errors.
template<class F, class... A>
concept left_ok = requires(F& f, A&&... a) {
    gold::pack_fold_left(f, static_cast<A&&>(a)...);
};
template<class F, class... A>
concept right_ok = requires(F& f, A&&... a) {
    gold::pack_fold_right(f, static_cast<A&&>(a)...);
};
struct invalid {};
struct sink { void operator()(int, int) const; };
struct A {};
struct B {};
struct C {};
struct AB {};
struct combine {
    AB operator()(A, B) &;
    int operator()(AB, C) &;
};
static_assert(!left_ok<invalid> && !right_ok<invalid>);
static_assert(left_ok<invalid, int> && right_ok<invalid, int>);
static_assert(!left_ok<invalid, int, int> && !right_ok<invalid, int, int>);
static_assert(!left_ok<sink, int, int> && !right_ok<sink, int, int, int>);
static_assert(left_ok<combine, A, B, C> && !right_ok<combine, A, B, C>);
static_assert(!left_ok<combine, A, B, B>);

// 3. Check each arity, a throwing step and a throwing final extraction.
constexpr auto add = [](int a, int b) noexcept { return a + b; };
constexpr auto may_throw = [](int a, int b) { return a + b; };
static_assert(noexcept(gold::pack_fold_left(add, 1)));
static_assert(noexcept(gold::pack_fold_right(add, 1, 2)));
static_assert(noexcept(gold::pack_fold_left(add, 1, 2, 3)));
static_assert(noexcept(gold::pack_fold_right(add, 1, 2, 3)));
static_assert(!noexcept(gold::pack_fold_left(may_throw, 1, 2, 3)));
struct result { result(result&&) noexcept(false); };
struct factory {
    template<class T, class U>
    result operator()(T&&, U&&) const noexcept;
};
static_assert(noexcept(gold::pack_fold_left(factory{}, 1, 2)));
static_assert(!noexcept(gold::pack_fold_right(factory{}, 1, 2, 3)));

// 4. A two-operand fold can return a prvalue without extracting it from storage.
struct fixed {
    int value;
    constexpr explicit fixed(int v) : value(v) {}
    fixed(const fixed&) = delete;
    fixed(fixed&&) = delete;
};
constexpr auto build = [](int a, int b) { return fixed(a - b); };
static_assert(gold::pack_fold_left(build, 7, 2).value == 5);
static_assert(gold::pack_fold_right(build, 7, 2).value == 5);

// 5. Observe accidental copies even when the accumulator is copyable.
struct tracked {
    int copies = 0;
    constexpr tracked() = default;
    constexpr tracked(const tracked& x) : copies(x.copies + 1) {}
    constexpr tracked(tracked&&) = default;
};
constexpr auto merge = [](tracked x, tracked y) {
    x.copies += y.copies;
    return x;
};
static_assert(gold::pack_fold_left(merge, tracked{}, tracked{}, tracked{}).copies == 0);
static_assert(gold::pack_fold_right(merge, tracked{}, tracked{}, tracked{}).copies == 0);

// 6. Controls that should pass on both versions.
constexpr auto sub = [](int x, int y) { return x - y; };
static_assert(gold::pack_fold_left(sub, 10, 3, 2) == 5);
static_assert(gold::pack_fold_right(sub, 10, 3, 2) == 9);
static_assert(std::same_as<decltype(gold::pack_fold_left(sub, std::declval<const int&>())), const int&>);
static_assert(std::same_as<decltype(gold::pack_fold_right(sub, 1)), int&&>);
static_assert([] {
    int a = 1, b = 2, c = 3;
    auto first = [](int& x, int&) -> int& { return x; };
    return &gold::pack_fold_left(first, a, b, c) == &a &&
           &gold::pack_fold_right(first, a, b, c) == &a;
}());

int main() {}