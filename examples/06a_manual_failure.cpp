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
    explicit Ticket(int id) {
        if (id < 0) {
            throw std::invalid_argument("negative id");
        }
    }
};

int main() {
    void* raw = ::operator new(sizeof(Ticket));
    try {
        // Стандартная placement delete не вернёт наш блок.
        (void)::new (raw) Ticket(-1);
    } catch (const std::invalid_argument&) {
        ::operator delete(raw);
        std::cout << "failed construction: storage released\n";
        return 0;
    } catch (...) {
        ::operator delete(raw);
        throw;
    }

    // Защитная ветвь на случай изменения учебного конструктора.
    static_cast<Ticket*>(raw)->~Ticket();
    ::operator delete(raw);
    check(false, "expected constructor exception");
}
