#include <iostream>
#include <memory>
#include <stdexcept>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int main() {
    std::allocator<int> first;
    std::allocator<int> second;
    int* p = first.allocate(1);

    // Равные аллокаторы могут освобождать блоки друг друга.
    check(first == second, "standard allocators compare equal");
    second.deallocate(p, 1);
    std::cout << "compatible allocators: OK\n";
}
