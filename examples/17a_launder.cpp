#include <cstddef>
#include <iostream>
#include <new>
#include <stdexcept>

struct Ticket {
    int number;
};

int main() {
    // Память подходящего размера и выравнивания.
    alignas(Ticket) std::byte buffer[sizeof(Ticket)];

    // Создаём Ticket. Placement new уже возвращает правильный Ticket*.
    auto* direct = ::new (static_cast<void*>(buffer)) Ticket{7};

    // Если сохранили только адрес буфера, получаем указатель на живой Ticket.
    // Сам reinterpret_cast не создаёт объект и не гарантирует указатель на него.
    auto* recovered = std::launder(reinterpret_cast<Ticket*>(buffer));

    if (direct != recovered || recovered->number != 7) {
        throw std::runtime_error("unexpected object");
    }
    std::cout << "same object: " << recovered->number << '\n';

    // Объект один, хотя указателей два; уничтожаем его один раз.
    recovered->~Ticket();
}
