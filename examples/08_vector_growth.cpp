#include <array>
#include <iostream>
#include <stdexcept>
#include <vector>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// The same insertion task with and without preparing storage in advance.
// A capacity change during push_back means the vector had to grow its storage.
void append(bool prepare) {
    std::vector<int> v{10, 20, 30};
    std::cout << (prepare ? "reserve first" : "ordinary push_back")
              << ": initial capacity=" << v.capacity() << '\n';
    if (prepare) {
        v.reserve(8);
        check(v.size() == 3 && v.capacity() >= 8, "reserve contract");
        std::cout << "after reserve: size=" << v.size()
                  << ", capacity=" << v.capacity() << '\n';
    }
    int growths = 0;
    for (int x = 40; x <= 80; x += 10) {
        const auto old_capacity = v.capacity();
        v.push_back(x);
        if (v.capacity() != old_capacity) {
            ++growths;
            std::cout << "push_back(" << x << "): capacity "
                      << old_capacity << " -> " << v.capacity() << '\n';
        }
    }
    std::cout << "growths during append: " << growths << '\n';
    check(v.size() == 8, "same size");
    for (std::size_t i = 0; i < v.size(); ++i) {
        check(v[i] == 10 * static_cast<int>(i + 1), "same values");
    }
    if (prepare) {
        check(growths == 0, "no reallocation during reserved append");
    }
}

int main() {
    append(false);
    append(true);
    // In contrast, an array contains its fixed number of elements directly.
    std::array<int, 3> a{10, 20, 30};
    check(a.size() == 3, "array size fixed");
}
