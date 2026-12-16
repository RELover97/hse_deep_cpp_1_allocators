#include <cstddef>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// Линейная арена над внешним массивом байтов. Не владеет этим массивом.
// Массив и арена должны существовать дольше всех выделенных блоков.
class LinearArena {
public:
    LinearArena(std::byte* buffer, std::size_t capacity) noexcept
        : buffer_(buffer), capacity_(capacity) {
    }

    LinearArena(const LinearArena&) = delete;
    LinearArena& operator=(const LinearArena&) = delete;

    void* allocate(std::size_t bytes, std::size_t alignment) {
        // Предусловия: bytes > 0, alignment — допустимое выравнивание (степень двух).
        void* candidate = buffer_ + used_;
        std::size_t space = capacity_ - used_;
        // std::align сдвигает candidate и вычитает из space только padding.
        // Если выровненный блок не помещается, возвращает nullptr.
        void* result = std::align(alignment, bytes, candidate, space);
        if (result == nullptr) {
            throw std::bad_alloc{};
        }
        // Фиксируем новый курсор только при успехе: padding и размер блока.
        used_ = capacity_ - space + bytes;
        ++allocations_;
        return result;
    }

    void reset() noexcept {
        // ПРЕДУСЛОВИЕ: все объекты И контейнеры, использующие арену, уничтожены.
        used_ = 0;
        allocations_ = 0;
    }

    std::size_t used() const noexcept {
        return used_;
    }

    std::size_t allocations() const noexcept {
        return allocations_;
    }

private:
    std::byte* buffer_;
    std::size_t capacity_;
    std::size_t used_ = 0;
    std::size_t allocations_ = 0;
};

int main() {
    alignas(8) std::byte buffer[32];
    LinearArena arena(buffer, sizeof(buffer));
    auto* a = static_cast<std::byte*>(arena.allocate(3, 1));
    auto* b = static_cast<std::byte*>(arena.allocate(8, 8));
    // First request occupies [0,3); padding [3,8); second block [8,16).
    check(a == buffer && b == buffer + 8, "alignment");
    check(arena.used() == 16, "cursor includes padding");
    std::cout << "offsets: 0, 8; used: " << arena.used() << '\n';
    try {
        (void)arena.allocate(17, 1); // Only 16 bytes remain.
        check(false, "expected exhaustion");
    } catch (const std::bad_alloc&) {
        check(arena.used() == 16, "failure leaves cursor unchanged");
        std::cout << "out of space; cursor unchanged\n";
    }
    // No objects or container allocations are live here; abandon raw blocks.
    arena.reset();
    check(arena.allocate(3, 1) == buffer, "reuse after reset");
}
