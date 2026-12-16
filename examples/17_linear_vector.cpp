#include <cstddef>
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

int main() {
    alignas(int) std::byte buffer[4096];
    LinearArena arena(buffer, sizeof(buffer));
    using List = std::vector<int, LinearAllocator<int>>;
    std::size_t target = 0;
    std::size_t twice_used = 0;

    // A. Сначала резервируем мало, затем увеличиваем ёмкость.
    {
        List v{LinearAllocator<int>{arena}};
        v.reserve(4);
        for (int i = 1; i <= 4; ++i) {
            v.push_back(i);
        }
        const auto first_used = arena.used();
        const auto old_capacity = v.capacity();

        // Гарантируем перераспределение даже при иной политике роста STL.
        target = old_capacity + 1;
        v.reserve(target);
        v.push_back(5);
        check(v.size() == 5 && v[3] == 4 && v[4] == 5, "values preserved");
        check(arena.allocations() == 2, "two allocations retained");
        twice_used = arena.used();

        std::cout << "A: capacity " << old_capacity << " -> " << v.capacity()
                  << ", bytes " << first_used << " + "
                  << twice_used - first_used << " = " << twice_used
                  << ", allocations: " << arena.allocations() << '\n';

        v.clear();
        check(arena.used() == twice_used, "clear does not reclaim arena bytes");
    }
    // Старый блок остался занят даже после уничтожения vector.
    check(arena.used() == twice_used, "deallocate does not reclaim blocks");
    arena.reset();

    // B. Сразу резервируем тот же конечный размер запроса.
    {
        List v{LinearAllocator<int>{arena}};
        v.reserve(target);
        for (int i = 1; i <= 5; ++i) {
            v.push_back(i);
        }
        check(arena.allocations() == 1, "one allocation");
        check(v.size() == 5 && v[3] == 4 && v[4] == 5, "same resulting values");
        std::cout << "B: capacity " << v.capacity()
                  << ", bytes " << arena.used()
                  << ", allocations: " << arena.allocations() << '\n';
    }
    arena.reset();
    check(arena.used() == 0, "reset reclaims entire arena logically");
}
