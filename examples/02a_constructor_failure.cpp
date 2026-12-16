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
    try {
        // Память уже выделена, но конструктор не завершится.
        (void)new Ticket(-1);
        check(false, "expected exception");
    } catch (const std::invalid_argument&) {
        std::cout << "caught exception\n";
    }

    // new сам вызвал парную функцию освобождения, но не ~Ticket().
    check(Ticket::allocations == 1 && Ticket::releases == 1,
          "automatic rollback");
    check(Ticket::destroyed == 0, "no complete object");
}
