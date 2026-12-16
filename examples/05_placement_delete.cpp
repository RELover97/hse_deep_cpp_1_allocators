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

// Буфер рассчитан на один Ticket. Флаг запрещает перезаписать живой объект.
struct Slot {
    alignas(int) std::byte bytes[sizeof(int)];
    bool occupied = false;
};

struct Ticket {
    int id;

    // Получаем адрес существующего массива и помечаем место занятым.
    // Если оно уже занято, новый объект здесь создавать нельзя.
    static void* operator new(std::size_t n, Slot& slot) {
        if (slot.occupied || n > sizeof(slot.bytes)) {
            throw std::bad_alloc{};
        }
        slot.occupied = true;
        std::cout << "slot occupied\n";
        return slot.bytes;
    }

    // Если конструктор бросит исключение, new вызовет эту функцию.
    // Массив не удаляем: только снимаем отметку о занятости.
    static void operator delete(void*, Slot& slot) noexcept {
        slot.occupied = false;
        std::cout << "slot free after exception\n";
    }

    explicit Ticket(int number) : id(number) {
        std::cout << "constructor " << id << '\n';
        if (id < 0) {
            throw std::invalid_argument("negative id");
        }
    }

    ~Ticket() {
        std::cout << "destructor " << id << '\n';
    }
};

// В учебном Slot место рассчитано именно на данный Ticket.
static_assert(sizeof(Ticket) <= sizeof(Slot::bytes));
static_assert(alignof(Ticket) <= alignof(Slot));

int main() {
    Slot slot;

    // Номер -1 недопустим: память получена, но Ticket не будет создан.
    try {
        (void)new (slot) Ticket(-1);
        check(false, "expected constructor exception");
    } catch (const std::invalid_argument&) {
        check(!slot.occupied, "slot must be available again");
        std::cout << "caught exception; slot is free\n";
    }

    // Проверяем результат: тот же массив снова можно использовать.
    Ticket* p = new (slot) Ticket(7);
    check(slot.occupied && p->id == 7, "retry succeeded");
    p->~Ticket();
    slot.occupied = false;
    std::cout << "slot free after destruction\n";
}
