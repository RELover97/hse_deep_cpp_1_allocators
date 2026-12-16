#include <iostream>
#include <stdexcept>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// Номер билета — единственное поле. Сообщения позволяют наблюдать
// создание и уничтожение объекта, а не только значение указателя.
struct Ticket {
    int id;

    explicit Ticket(int number) : id(number) {
        std::cout << "constructor " << id << '\n';
    }

    ~Ticket() {
        std::cout << "destructor " << id << '\n';
    }
};

int main() {
    // new создаёт Ticket и возвращает указатель на него.
    Ticket* p = new Ticket(7);
    std::cout << "id = " << p->id << '\n';
    check(p->id == 7, "ticket number");

    // delete уничтожает Ticket и освобождает его хранилище.
    delete p;

    // Сам указатель p всё ещё существует. Использовать старый адрес нельзя.
    p = nullptr;
}
