#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <vector>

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

template<class T>
class LinearAllocator {
public:
    using value_type = T;

    // Другой тип элементов, та же стратегия выделения памяти.
    template<class U>
    struct rebind {
        using other = LinearAllocator<U>;
    };
    // Разные арены не взаимозаменяемы.
    using is_always_equal = std::false_type;

    explicit LinearAllocator(LinearArena& arena) noexcept : arena_(&arena) {
    }

    // Копия или смена типа сохраняет ресурс, а не создаёт новый курсор.
    template<class U>
    LinearAllocator(const LinearAllocator<U>& other) noexcept
        : arena_(other.resource()) {
    }

    T* allocate(std::size_t n) {
        if (n == 0) {
            return nullptr;
        }
        // Проверяем умножение до перевода количества элементов в байты.
        if (n > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
            throw std::bad_array_new_length{};
        }
        const auto bytes = n * sizeof(T);
        void* p = arena_->allocate(bytes, alignof(T));
        // Модель времени жизни с исправлением P0593R6: создаём хранилище
        // массива, не конструируя элементы T. Синтаксис доступен в C++17;
        // тонкость первоначальной редакции стандарта описана в README_DEEP.
        return std::launder(reinterpret_cast<T*>(::new (p) std::byte[bytes]));
    }

    void deallocate(T*, std::size_t) noexcept {
        // Намеренно пустая операция: отдельные блоки не переиспользуются.
        // К этому моменту vector уже уничтожил элементы старого блока.
    }

    LinearArena* resource() const noexcept {
        return arena_;
    }

    // Равенство означает совместимость возврата выделенных блоков.
    template<class U>
    bool operator==(const LinearAllocator<U>& other) const noexcept {
        return arena_ == other.resource();
    }

    // До C++20 неравенство нужно определить отдельно.
    template<class U>
    bool operator!=(const LinearAllocator<U>& other) const noexcept {
        return !(*this == other);
    }

private:
    LinearArena* arena_;
};

struct alignas(64) Wide {
    int value;
};

int main() {
    alignas(64) std::byte first[1024];
    alignas(64) std::byte second[1024];
    LinearArena a(first, sizeof(first));
    LinearArena b(second, sizeof(second));
    LinearAllocator<int> x(a), y(b);
    using WideAllocator = LinearAllocator<int>::rebind<Wide>::other;
    using Traits = std::allocator_traits<LinearAllocator<int>>;
    static_assert(std::is_same_v<WideAllocator, Traits::rebind_alloc<Wide>>);
    WideAllocator wide(x); // Шаблонный конструктор сохраняет адрес арены a.
    LinearAllocator<int> copy(x);
    check(x == copy && !(x != copy), "copy uses same resource");
    check(x == wide && !(x != wide) && !(x == y) && x != y,
          "allocator equality follows resource");
    check(x.allocate(0) == nullptr, "zero request policy");
    std::cout << "shared resource and zero request: OK\n";
    try {
        (void)wide.allocate(std::numeric_limits<std::size_t>::max());
        check(false, "overflow must fail");
    } catch (const std::bad_array_new_length&) {
        check(a.used() == 0, "overflow must not advance cursor");
        std::cout << "overflow: rejected, cursor unchanged\n";
    }
    {
        std::vector<Wide, LinearAllocator<Wide>> v(wide);
        v.emplace_back(Wide{42});
        check(reinterpret_cast<std::uintptr_t>(v.data()) % alignof(Wide) == 0,
              "over-aligned storage");
        check(v.front().value == 42, "over-aligned object");
        std::cout << "alignas(64): OK\n";
        const auto before = a.used();
        try {
            v.reserve(1000); // Impossible in this arena.
            check(false, "expected exhaustion");
        } catch (const std::bad_alloc&) {
            check(a.used() == before && v.size() == 1 && v[0].value == 42,
                  "failed reserve preserves vector and cursor");
            std::cout << "failed reserve: vector and cursor unchanged\n";
        }
    }
    a.reset();
}
