#include <gold/hive>
#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <random>
#include <ranges>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace {

    using Hive = gold::hive<int>;
    static_assert(std::bidirectional_iterator<Hive::iterator>);
    static_assert(std::three_way_comparable<Hive::iterator>);
    static_assert(std::ranges::bidirectional_range<const Hive>);
    static_assert(!std::ranges::random_access_range<Hive>);
    static_assert(std::convertible_to<Hive::iterator, Hive::const_iterator>);
    static_assert(!std::convertible_to<Hive::const_iterator, Hive::iterator>);
    static_assert(Hive::is_within_hard_limits(Hive::block_capacity_default_limits()));

    constexpr bool test_constant_storage() {
        Hive a(gold::hive_limits(4, 4));
        a.reserve(16);
        for (int i = 0; i < 12; ++i)
            a.emplace(i);
        const auto saved = std::next(a.begin(), 7);
        const int* p = &*saved;
        a.erase(std::next(a.begin()), std::next(a.begin(), 6));
        a.emplace(99);
        if (std::as_const(a).get_iterator(p) != saved || *p != 7)
            return false;
        Hive b(gold::hive_limits(4, 8));
        b.emplace(-1);
        b.splice(a);
        if (!a.empty() || b.get_iterator(p) != saved || *b.rbegin() != 11)
            return false;
        auto copy = b;
        Hive moved(std::move(copy));
        moved.reshape({ 8, 8 });
        moved.shrink_to_fit();
        moved.trim_capacity();
        swap(b, moved);
        return b.size() == 9 && b.capacity() == 16 && moved.get_iterator(p) == saved;
    }

    static_assert([] {
        Hive h(gold::hive_limits(8, 8));
        h.insert(32, 42);
        h.erase(std::next(h.begin(), 3), std::next(h.begin(), 13));
        h.clear();
        h.insert(32, 7);
        return h.capacity() == 32 && std::ranges::all_of(h, [](int v) { return v == 7; });
    }());

    constexpr auto test_constant_result() {
        Hive h { 7, 9, 3, 7, 5, 1, 3 };
        h.insert_range(std::views::iota(10, 15));
        h.sort();
        h.unique();
        gold::erase(h, 9);
        gold::erase_if(h, [](int v) { return v >= 10; });
        std::array<int, 4> result {};
        if (h.size() == result.size())
            std::ranges::copy(h, result.begin());
        return result;
    }

    static_assert(test_constant_storage());
    static_assert(test_constant_result() == std::array { 1, 3, 5, 7 });

    struct Fixed {
        int value;
        constexpr explicit Fixed(int v) : value(v) {}
        Fixed(const Fixed&) = delete;
        Fixed(Fixed&&) = delete;
        constexpr ~Fixed() {}
    };

    static_assert([] {
        gold::hive<Fixed> h;
        h.emplace(7);
        auto p = h.emplace(8);
        h.erase(h.begin());
        h.emplace(9);
        return p->value == 8 && h.size() == 2;
    }());

    static_assert([] {
        Hive h(gold::hive_limits(5, 5));
        h.insert_range(std::views::iota(0, 23));
        auto keep = std::next(h.begin(), 16);
        auto value = *keep;
        h.erase(std::next(h.begin(), 2));
        h.erase(std::next(h.begin(), 7));
        auto after = h.erase(std::next(h.begin(), 3), keep);
        return after == keep && *after == value && std::distance(h.begin(), after) == 3
            && std::ranges::distance(h.rbegin(), h.rend()) == 10;
    }());

    struct alignas(128) Aligned {
        int x;
        explicit Aligned(int i) : x(i) {}
    };

    struct Copies {
        static inline int budget = 0, live = 0;
        int value;
        explicit Copies(int x) : value(x) { ++live; }
        Copies(const Copies& x) : value(x.value) {
            if (!budget--)
                throw std::runtime_error("copy failed");
            ++live;
        }
        ~Copies() { --live; }
    };

    struct Resource final : std::pmr::memory_resource {
        std::size_t live = 0;
        std::size_t budget = 0;

        void* do_allocate(std::size_t n, std::size_t align) override {
            if (!budget)
                throw std::bad_alloc();
            auto p = std::pmr::new_delete_resource()->allocate(n, align);
            --budget;
            ++live;
            return p;
        }

        void do_deallocate(void* p, std::size_t n, std::size_t align) override {
            --live;
            std::pmr::new_delete_resource()->deallocate(p, n, align);
        }

        bool do_is_equal(const std::pmr::memory_resource& x) const noexcept override {
            return this == &x;
        }
    };

    void test_allocations() {
        Resource r;
        {
            gold::pmr::hive<int> h(gold::hive_limits(8, 8), &r);
            r.budget = 2;
            try {
                h.reserve(24);
                assert(false);
            } catch (const std::bad_alloc&) {
                assert(r.live == 0 && h.capacity() == 0);
            }
            r.budget = 3;
            h.insert(24, 5);
            assert(h.capacity() == 24 && r.live == 3);
            h.erase(std::next(h.begin(), 3), std::next(h.begin(), 21));
            h.insert(18, 7);
            assert(r.live == 3 && h.size() == 24);
            h.clear();
            h.trim_capacity();
        }
        assert(r.live == 0);
    }

    void test_storage() {
        gold::hive<Aligned> a;
        for (int i = 0; i < 257; ++i) {
            auto it = a.emplace(i);
            assert(reinterpret_cast<std::uintptr_t>(&*it) % alignof(Aligned) == 0);
            assert(a.get_iterator(&*it) == it);
        }
        a.erase(std::next(a.begin(), 6), std::next(a.begin(), 206));
        assert(std::next(a.begin(), 6)->x == 206);
        gold::hive<unsigned char> bytes(gold::hive_limits(255, 255));
        bytes.insert(510, 255);
        bytes.erase(std::next(bytes.begin(), 1), std::next(bytes.begin(), 509));
        bytes.insert(508, 17);
        assert(bytes.size() == 510 && bytes.capacity() == 510);
        for (int k = 0; k < 10; ++k) {
            gold::hive<Copies> h(gold::hive_limits(8, 8));
            Copies x(3);
            Copies::budget = 16;
            h.insert(16, x);
            h.erase(std::next(h.begin(), 1), std::next(h.begin(), 6));
            Copies::budget = k;
            try {
                h.insert(12, x);
                assert(false);
            } catch (const std::runtime_error&) {
                assert(h.size() == std::size_t(11 + k));
                assert(Copies::live == 12 + k);
            }
            Copies::budget = 30;
            h.insert(30, x);
            h.erase(std::next(h.begin(), 2), std::prev(h.end(), 2));
            assert(h.size() == 4 && Copies::live == 5);
        }
        assert(!Copies::live);
    }

    void test_mixed_ranges(unsigned block_size) {
        std::mt19937 rng(9437 + block_size);
        Hive h(gold::hive_limits(block_size, block_size));
        int id = 0;
        for (int round = 0; round < 1200; ++round) {
            const auto n = h.size();
            std::vector<int> old(h.begin(), h.end());
            if (n < 25 || (n < 250 && rng() % 2)) {
                const int length = 1 + rng() % 35;
                h.insert_range(std::views::iota(id, id + length));
                for (int i = 0; i < length; ++i)
                    old.push_back(id++);
                std::vector<int> now(h.begin(), h.end());
                std::ranges::sort(now);
                std::ranges::sort(old);
                assert(now == old);
            } else {
                const auto i = rng() % n;
                const auto length = rng() % (n - i + 1);
                auto first = std::next(h.begin(), i);
                auto last = std::next(first, length);
                auto after = h.erase(first, last);
                assert(after == std::next(h.begin(), i));
                old.erase(old.begin() + i, old.begin() + i + length);
                assert(std::ranges::equal(h, old));
            }
            std::vector<int> values(h.begin(), h.end());
            assert(h.size() == values.size());
            for (int trial = 0; trial < 8; ++trial) {
                const auto i = rng() % (values.size() + 1);
                const auto j = rng() % (values.size() + 1);
                auto p = std::next(h.begin(), i);
                auto q = std::prev(h.end(), values.size() - j);
                assert(std::next(p, std::ptrdiff_t(j) - std::ptrdiff_t(i)) == q);
                assert(i == values.size() ? p == h.end() : *p == values[i]);
            }
            assert(std::equal(h.rbegin(), h.rend(), values.rbegin(), values.rend()));
        }
    }

    void test_operations() {
        int a[] { 4, 4, 2, 2, 8, 9, 9 };
        gold::hive h(std::from_range, a);
        static_assert(std::same_as<decltype(h), Hive>);
        h.sort();
        assert(h.unique() == 3);
        assert(std::ranges::equal(h, std::array { 2, 4, 8, 9 }));
        assert(gold::erase(h, 4) == 1);
        assert(gold::erase_if(h, [](int v) { return v > 5; }) == 2);
        h.assign_range(std::views::iota(0, 64));
        auto it = h.erase(std::next(h.begin(), 4), std::next(h.begin(), 59));
        assert(*it == 59 && h.size() == 9);
        h.insert_range(std::views::iota(100, 120));
        h.sort(std::greater<> {});
        assert(std::ranges::is_sorted(h, std::greater<> {}));
        h.reshape({ 16, 16 });
        assert(h.size() == 29 && h.block_capacity_limits().min == 16);
        h.reserve(256);
        h.trim_capacity(96);
        assert(h.capacity() >= 96);
        h.shrink_to_fit();
        assert(h.capacity() >= h.size());
        Hive copy(gold::hive_limits(32, 32));
        copy = h;
        assert(copy.block_capacity_limits().min == 32);
        assert(std::ranges::equal(copy, h));
        auto p = &*copy.begin();
        Hive moved(std::move(copy));
        assert(&*moved.begin() == p);
        swap(moved, h);
        assert(&*h.begin() == p);
        h.clear();
        h.trim_capacity();
        assert(h.capacity() == 0);
    }

    void test_holes() {
        Hive h(gold::hive_limits(8, 8));
        for (int i = 0; i < 8; ++i)
            h.emplace(i);
        const auto original = h.capacity();
        std::array<int*, 8> address;
        int i = 0;
        for (int& v : h)
            address[i++] = &v;
        // Erase two disjoint runs, then join them through their middle slot.
        for (int j : { 1, 2, 5, 4, 3 })
            h.erase(h.get_iterator(address[j]));
        assert(std::next(h.begin()) == h.get_iterator(address[6]));
        assert(std::prev(h.get_iterator(address[6])) == h.begin());
        for (int j = 0; j < 5; ++j)
            h.emplace(20 + j);
        assert(h.capacity() == original);
        assert(*address[0] == *h.begin());
        assert(*address[6] == *std::next(h.begin(), 6));
        assert(*address[7] == *h.rbegin());
    }

    void test_splice() {
        Hive a(gold::hive_limits(8, 16)), b(gold::hive_limits(8, 8));
        a.insert(19, 1);
        b.insert(16, 2);
        b.reserve(80);
        b.erase(b.begin());
        const auto it = b.begin();
        const auto p = &*it;
        a.splice(b);
        assert(b.empty() && a.size() == 34);
        assert(b.capacity() >= 64);
        assert(a.get_iterator(p) == it && &*it == p);
        assert(std::as_const(a).get_iterator(p) == it);
        assert(std::distance(it, a.end()) > 0);
        Hive c(gold::hive_limits(32, 32));
        c.emplace(7);
        try {
            a.splice(c);
            assert(false);
        } catch (const std::length_error&) {
            assert(c.size() == 1 && a.size() == 34);
        }
        b.emplace(77);
        assert(*b.begin() == 77);
    }

    struct Item {
        static inline int live = 0;
        int id;
        explicit Item(int n) : id(n) {
            if (n < 0)
                throw std::runtime_error("constructor failure");
            ++live;
        }
        Item(const Item&) = delete;
        Item(Item&&) = delete;
        ~Item() { --live; }
    };

    void test_exceptions() {
        gold::hive<Item> h(gold::hive_limits(8, 8));
        for (int i = 0; i < 8; ++i)
            h.emplace(i);
        auto saved = h.begin();
        for (int i = 0; i < 2; ++i) {
            auto n = h.size();
            try {
                h.emplace(-1);
                assert(false);
            } catch (const std::runtime_error&) {
                assert(h.size() == n && saved->id == 0);
            }
            h.erase(std::next(h.begin(), 3));
        }
        h.emplace(80);
        h.emplace(81);
        assert(h.size() == 8 && Item::live == 8);
    }

    void test_clear_and_reuse() {
        gold::hive<Item> items(gold::hive_limits(8, 8));
        items.reserve(80);
        const auto cap = items.capacity();
        for (int pass = 0; pass < 8; ++pass) {
            for (int i = 0; i < 80; ++i)
                items.emplace(i);
            gold::erase_if(items, [](const Item& x) { return x.id % 3 == 0; });
            assert(Item::live == 53);
            items.clear();
            assert(items.empty() && Item::live == 0 && items.capacity() == cap);
        }
    }

    void test_allocator() {
        std::pmr::unsynchronized_pool_resource a, b;
        gold::pmr::hive<int> x(&a), y(&b);
        x.insert(50, 4);
        y = std::move(x);
        assert(y.size() == 50 && y.get_allocator().resource() == &b);
        x = y;
        assert(x.size() == 50 && x.get_allocator().resource() == &a);
        gold::pmr::hive<int> z(std::pmr::null_memory_resource());
        try {
            z.emplace(1);
            assert(false);
        } catch (const std::bad_alloc&) {
            assert(z.empty());
        }
    }

    void test_random(unsigned n) {
        std::mt19937 rng(4444 + n);
        Hive h(gold::hive_limits(n, n));
        std::unordered_map<int, Hive::iterator> live;
        h.reserve(n * 7);
        for (int i = 0; i < 5000; ++i) {
            if (live.empty() || (live.size() < 180 && rng() % 100 < 53)) {
                const auto before = h.capacity();
                auto it = h.emplace(i);
                if (h.size() <= before)
                    assert(h.capacity() == before);
                live.emplace(i, it);
            } else {
                auto e = std::next(live.begin(), rng() % live.size());
                auto it = e->second;
                auto next = std::next(it);
                const bool last = next == h.end();
                auto result = h.erase(it);
                if (last)
                    assert(result == h.end());
                else
                    assert(result == next);
                live.erase(e);
            }
            if (i % 83 == 0)
                h.trim_capacity();
            assert(h.size() == live.size() && h.capacity() >= h.size());
            auto back = h.end();
            std::size_t count = 0;
            for (auto it = h.begin(); it != h.end(); ++it) {
                assert(++count <= live.size());
                assert(live.at(*it) == it && it < h.cend());
                assert(h.get_iterator(&*it) == it);
                auto next = std::next(it);
                assert(it < next && std::prev(next) == it);
                --back;
                assert(live.at(*back) == back);
            }
            assert(count == live.size() && back == h.begin());
        }
    }

} // namespace

int main() {
    test_allocations();
    test_storage();
    for (unsigned n : { 1, 2, 7, 16, 63, 255 })
        test_mixed_ranges(n);
    test_operations();
    test_holes();
    test_splice();
    test_exceptions();
    assert(Item::live == 0);
    test_clear_and_reuse();
    test_allocator();
    for (unsigned n : { 8, 13, 32, 255 })
        test_random(n);
    std::cout << "hive tests passed\n";
}
