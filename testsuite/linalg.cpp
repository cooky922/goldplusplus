#include <gold/linalg>
#include <format>
#include <print>

/// to_string
template <typename T, std::size_t N>
std::string to_string(const gold::linalg::basic_vec<T, N>& v) {
    std::string out;
    out.append("[");
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (i != 0)
            out.append(", ");
        out.append(std::format("{}", v[i]));
    }
    out.append("]");
    return out;
}

/// print_mat
template <typename T, std::size_t R, std::size_t C>
std::string to_string(const gold::linalg::basic_mat<T, R, C>& m) {
    std::string out;
    out.append("[");
    for (std::size_t i = 0; i < m.row_size(); ++i) {
        out.append("[");
        for (std::size_t j = 0; j < m.column_size(); ++j) {
            if (j != 0)
                out.append(", ");
            out.append(std::format("{}", m[i, j]));
        }
        out.append(std::format("]{}", i + 1 < m.row_size() ? ", " : ""));
    }
    out.append("]");
    return out;
}

int main() {
    using gold::linalg::vec_3f;
    using gold::linalg::mat_2x2f;

    vec_3f u {1.0f, 2.0f, 3.0f};
    vec_3f v {4.0f, 5.0f, 6.0f};

    std::println("u = {}", to_string(u));
    std::println("v = {}", to_string(v));

    auto sum = gold::linalg::add(u, v);
    std::println("u + v = {}", to_string(sum));

    float dot_product = gold::linalg::dot(u, v);
    float magnitude = gold::linalg::norm(u);
    std::println("u . v = {}, ||u|| = {}", dot_product, magnitude);

    mat_2x2f A {1, 2, 3, 4};
    std::println("mat A: {}", to_string(A));

    float det = gold::linalg::determinant(A);
    std::println("det(A) = {}", det);
}
