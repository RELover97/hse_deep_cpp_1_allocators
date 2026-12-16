#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

struct alignas(64) Wide {
    int value;
};

int main() {
    std::allocator<Wide> a;
    Wide* p = a.allocate(1);
    // Проверяем только адрес, объект Wide ещё не создаём.
    check(reinterpret_cast<std::uintptr_t>(p) % alignof(Wide) == 0,
          "aligned storage");
    a.deallocate(p, 1);
    std::cout << "alignment: OK\n";
}
