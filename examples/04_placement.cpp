#include <cstddef>
#include <iostream>
#include <new>
#include <stdexcept>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

struct Ticket {
    int id;

    explicit Ticket(int number) : id(number) {
        std::cout << "construct " << id << '\n';
    }

    ~Ticket() {
        std::cout << "destroy " << id << '\n';
    }
};

int main() {
    // Достаточный размер и выравнивание; массив жив до конца main.
    alignas(Ticket) std::byte slot[sizeof(Ticket)];

    Ticket* p = ::new (static_cast<void*>(slot)) Ticket(7);
    check(p->id == 7, "ticket value");

    // Объект уничтожаем, а память массива не освобождаем через delete.
    p->~Ticket();
}
