#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

struct Ticket {
    int id;
};

int main() {
    // alignas устанавливает выравнивание начала массива.
    alignas(Ticket) std::byte slot[sizeof(Ticket)];
    const auto address = reinterpret_cast<std::uintptr_t>(slot);

    check(sizeof(slot) >= sizeof(Ticket), "enough bytes");
    check(address % alignof(Ticket) == 0, "aligned address");
    std::cout << "size: " << sizeof(slot) << " bytes\n"
              << "alignment: " << alignof(Ticket) << "\n"
              << "address remainder: 0\n";
    // std::align позволяет проверить пригодность участка до создания объекта.
    // В обоих отрицательных тестах placement new намеренно НЕ вызывается.
    void* candidate = slot;
    std::size_t space = sizeof(Ticket) - 1;
    check(std::align(alignof(Ticket), sizeof(Ticket), candidate, space)
          == nullptr, "too small");
    std::cout << "too few bytes: rejected\n";

    if (alignof(Ticket) > 1) {
        alignas(Ticket) std::byte buffer[sizeof(Ticket) + 1];
        candidate = buffer + 1;
        space = sizeof(Ticket);
        // Сдвиг к выровненному адресу оставит меньше sizeof(Ticket) байтов.
        check(std::align(alignof(Ticket), sizeof(Ticket), candidate, space)
              == nullptr, "misaligned and no room to adjust");
        std::cout << "misaligned address: rejected\n";
    }
    // Здесь ещё нет Ticket: проверили только свойства хранилища.
}
