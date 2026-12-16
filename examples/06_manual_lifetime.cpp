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
    // Для данного учебного типа конструктор успешно завершится.
    void* raw = ::operator new(sizeof(Ticket));
    Ticket* p = ::new (raw) Ticket(7);
    check(p->id == 7, "ticket value");

    // Обратный порядок: уничтожение объекта, возврат исходного блока.
    p->~Ticket();
    ::operator delete(raw);
}
