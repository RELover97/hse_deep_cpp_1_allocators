#include <iostream>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <vector>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int main() {
    std::vector<int> v;
    // Второй аргумент шаблона vector задан по умолчанию.
    using V = std::vector<int>;
    using A = std::allocator<int>;
    // is_same_v проверяет совпадение типов во время компиляции.
    static_assert(std::is_same_v<V, std::vector<int, A>>);

    // allocator_type — публичный псевдоним типа аллокатора.
    // Здесь не создаём объект и не выделяем память.
    static_assert(std::is_same_v<V::allocator_type, A>);

    // А теперь создаём объект этого типа: копию аллокатора v.
    // get_allocator() не возвращает ссылку на внутренний объект.
    V::allocator_type a = v.get_allocator();
    check(a == A{}, "default allocator");
    std::cout << "allocator_type = std::allocator<int> (checked at compile time)\n";

}
