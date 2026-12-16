#include <array>
#include <iostream>
#include <list>
#include <map>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int main() {
    // 1. Один вызов reserve: сравниваем исходное и конечное состояния.
    std::vector<int> v{10, 20, 30};
    const auto print_state = [&v](const char* label) {
        std::cout << label << ": sizeof(v) = " << sizeof(v)
                  << ", size = " << v.size()
                  << ", capacity = " << v.capacity()
                  << ", data = " << static_cast<const void*>(v.data()) << '\n';
    };
    print_state("before reserve");

    // reserve возвращает void, а не адрес.
    static_assert(std::is_same_v<decltype(v.reserve(8)), void>);
    // Если capacity < 8, vector получает новый блок и переносит элементы.
    // Если capacity >= 8, перераспределение не нужно.
    // Старый адрес только печатаем до reserve, не сохраняем и не используем.
    v.reserve(8);
    print_state("after reserve");
    check(v.size() == 3 && v.capacity() >= 8, "reserve contract");
    check(v[0] == 10 && v[1] == 20 && v[2] == 30, "values preserved");

}
