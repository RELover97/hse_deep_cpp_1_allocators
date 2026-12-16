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
    static inline int live = 0;

    explicit Ticket(int number) : id(number) {
        ++live;
    }

    ~Ticket() {
        --live;
    }
};

int main() {
    // Только функция выделения. В отличие от new Ticket(7),
    // она не знает класс Ticket и не вызывает его конструктор.
    void* raw = ::operator new(sizeof(Ticket));
    check(Ticket::live == 0, "no Ticket constructed");
    std::cout << "raw storage: " << raw << ", live = " << Ticket::live << '\n';

    // Билет не создавался, поэтому вызывать деструктор не нужно.
    ::operator delete(raw);
    std::cout << "raw storage released\n";
}
