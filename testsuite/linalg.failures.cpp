#include <gold/linalg>

#include <cassert>
#include <limits>
#include <stdexcept>

using namespace gold::linalg;

template <typename E, typename F>
void check_failure(F operation) {
    bool caught = false;
    try { operation(); }
    catch (const E&) { caught = true; }
    assert(caught);
}

int main() {
    check_failure<std::invalid_argument>([] { (void)basic_vec<int>(inplace_dynamic_fill, 0); });
    check_failure<std::invalid_argument>([] {
        const basic_vec<int> a{1, 2}, b{3, 4, 5};
        (void)add(a, b);
    });
    check_failure<std::invalid_argument>([] {
        const basic_vec<int> a{1, 2};
        basic_vec<int> out(inplace_dynamic_fill, 2, 9);
        try {
            cross(a.get_mdspan(), a.get_mdspan(), out.get_mdspan());
        } catch (...) {
            assert(out[0] == 9 && out[1] == 9);
            throw;
        }
    });
    check_failure<std::invalid_argument>([] { (void)mat_2x2d::identity().is_invertible(1); });
    check_failure<std::domain_error>([] { (void)vec_3i{}.normalized(); });
    check_failure<std::domain_error>([] {
        const mat_2x2d a{1, 2, 1, 2};
        (void)a.inversed();
    });
    check_failure<std::domain_error>([] {
        const mat_2x2d a{1, 0, std::numeric_limits<double>::infinity(), 1};
        (void)a.rank();
    });
    check_failure<std::overflow_error>([] {
        (void)mat_2x2i{std::numeric_limits<int>::max(), 0, 0, 2}.determinant();
    });
    check_failure<std::invalid_argument>([] { (void)perspective(0., 1., 1., 2.); });
    check_failure<std::invalid_argument>([] { (void)orthographic(0., 0., -1., 1.); });
}
