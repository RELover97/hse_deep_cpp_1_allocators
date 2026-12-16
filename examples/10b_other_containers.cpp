#include <array>
#include <iostream>
#include <list>
#include <map>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int main() {
    using A = std::allocator<int>;
    // list принимает аллокатор, array хранит элементы внутри себя.
    std::list<int, std::allocator<int>> l;
    std::array<int, 3> fixed{};
    check(l.empty() && fixed.size() == 3, "list and array");

    // У map тоже есть аллокатор. Для map тип элемента —
    // пара из константного ключа и значения.
    static_assert(std::is_same_v<std::list<int>::allocator_type, A>);
    using MapValue = std::pair<const int, int>;
    static_assert(std::is_same_v<std::map<int, int>::allocator_type,
                                 std::allocator<MapValue>>);
    std::cout << "container allocator types: OK\n";
}
