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
    alignas(Ticket) std::byte slot[sizeof(Ticket)];

    Ticket* p = ::new (static_cast<void*>(slot)) Ticket(7);
    p->~Ticket();

    // Новый объект на том же месте; используем новый указатель.
    p = ::new (static_cast<void*>(slot)) Ticket(9);
    check(p->id == 9, "second ticket");
    p->~Ticket();
}
