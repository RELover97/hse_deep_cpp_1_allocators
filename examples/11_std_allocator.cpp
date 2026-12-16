#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// Запрещён неявный конструктор без аргументов: allocate не должен его требовать.
struct Probe {
    int value;
    static inline int live = 0;

    explicit Probe(int v) noexcept : value(v) {
        ++live;
    }

    ~Probe() {
        --live;
    }
};

int main() {
    std::allocator<Probe> a;
    // allocate принимает число элементов, не число байтов.
    Probe* p = a.allocate(3);
    check(Probe::live == 0, "allocate does not construct elements");
    std::cout << "allocate(3): live = " << Probe::live << '\n';

    // Создаём только один объект по полученному адресу.
    ::new (static_cast<void*>(p)) Probe(7);
    check(Probe::live == 1 && p->value == 7, "one live object");
    std::cout << "placement new: live = " << Probe::live << '\n';

    // Уничтожаем только созданный объект, затем возвращаем весь блок.
    p->~Probe();
    check(Probe::live == 0, "object destroyed");
    a.deallocate(p, 3);
    std::cout << "destructor + deallocate: live = " << Probe::live << '\n';

}
