#include <cstddef>
#include <iostream>
#include <memory>
#include <stdexcept>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// Дополнение: std::construct_at появился в C++20.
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
    Ticket* p = std::construct_at(reinterpret_cast<Ticket*>(slot), 7);
    check(p->id == 7, "constructed ticket");
    std::destroy_at(p); // Эта функция доступна уже в C++17.
}
