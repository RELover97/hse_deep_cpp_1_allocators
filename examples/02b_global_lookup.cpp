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
    static inline int allocations = 0;
    static inline int releases = 0;
    static inline int destroyed = 0;
    int id;

    // Получает только хранилище; static подчёркивает отсутствие this.
    static void* operator new(std::size_t bytes);

    // Возвращает хранилище; деструктор вызывает само delete-выражение.
    static void operator delete(void* p) noexcept;

    explicit Ticket(int number) : id(number) {
        std::cout << "constructor " << id << '\n';
        if (id < 0) {
            throw std::invalid_argument("negative id");
        }
    }

    ~Ticket() {
        ++destroyed;
        std::cout << "destructor " << id << '\n';
    }
};

void* Ticket::operator new(std::size_t bytes) {
    // Делегируем получение хранилища глобальной функции.
    void* p = ::operator new(bytes);
    ++allocations;
    std::cout << "allocate " << bytes << " bytes\n";
    return p;
}

void Ticket::operator delete(void* p) noexcept {
    // Возвращаем именно тому источнику, который выделил блок.
    ++releases;
    std::cout << "release storage\n";
    ::operator delete(p);
}

int main() {
    // Поиск функций выделения и освобождения в Ticket.
    Ticket* a = new Ticket(7);
    delete a;

    // Явно выбираем глобальные функции. Конструктор и деструктор
    // по-прежнему выполняются автоматически.
    Ticket* b = ::new Ticket(9);
    ::delete b;

    // Классовые функции вызваны только первой парой выражений.
    check(Ticket::allocations == 1 && Ticket::releases == 1,
          "global lookup bypasses class functions");
    check(Ticket::destroyed == 2, "both objects destroyed");
}
