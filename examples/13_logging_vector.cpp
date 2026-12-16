#include <cstddef>
#include <cstdio>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template<class T>
struct LoggingAllocator {
    using value_type = T;

    // Другой тип элементов, та же стратегия выделения памяти.
    template<class U>
    struct rebind {
        using other = LoggingAllocator<U>;
    };
    LoggingAllocator() noexcept = default;

    // Контейнер может переадаптировать аллокатор к другому типу элементов.
    template<class U>
    LoggingAllocator(const LoggingAllocator<U>&) noexcept {
    }

    T* allocate(std::size_t n) {
        // Выделение (и выравнивание) выполняет std::allocator.
        T* p = std::allocator<T>{}.allocate(n);
        std::printf("allocate %zu elements\n", n);
        return p;
    }

    void deallocate(T* p, std::size_t n) noexcept {
        std::printf("deallocate %zu elements\n", n);
        std::allocator<T>{}.deallocate(p, n);
    }

    // Все экземпляры используют совместимый механизм выделения.
    // Все экземпляры делегируют совместимым std::allocator.
    template<class U>
    bool operator==(const LoggingAllocator<U>&) const noexcept {
        return true;
    }
    // До C++20 неравенство нужно определить отдельно.
    // В C++17 неравенство объявляем отдельно.
    template<class U>
    bool operator!=(const LoggingAllocator<U>& other) const noexcept {
        return !(*this == other);
    }

};

struct Item {
    int value;
    static inline int live = 0;
    explicit Item(int v) noexcept : value(v) {
        ++live;
        std::cout << "construct " << value << '\n';
    }
    Item(Item&& other) noexcept : value(other.value) {
        ++live;
        std::cout << "move " << value << '\n';
    }
    ~Item() {
        --live;
        std::cout << "destroy " << value << '\n';
    }
};

int main() {
    {
        std::vector<Item, LoggingAllocator<Item>> v;
        v.reserve(2);
        check(Item::live == 0, "reserve constructs nothing");
        v.emplace_back(10);
        v.emplace_back(20);
        // Request more than the current capacity, guaranteeing reallocation.
        v.reserve(v.capacity() + 1);
        check(Item::live == 2, "two live objects after relocation");
        v.clear(); // Destroys elements, retains allocated capacity.
        check(v.empty() && Item::live == 0, "clear destroys Items");
        std::cout << "capacity after clear: " << v.capacity() << '\n';
    } // Vector destructor releases its buffer via the allocator.
    check(Item::live == 0, "no surviving Items");
}
