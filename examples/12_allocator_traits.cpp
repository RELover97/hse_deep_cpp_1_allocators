#include <cstddef>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <type_traits>

// Аллокатор с обычными указателями, без собственных construct и destroy.
// Получение памяти делегируем std::allocator, чтобы исследовать только интерфейс.
template<class T>
struct MinimalAllocator {
    using value_type = T;

    // Другой тип элементов, та же стратегия выделения памяти.
    template<class U>
    struct rebind {
        using other = MinimalAllocator<U>;
    };

    MinimalAllocator() noexcept = default;

    template<class U>
    MinimalAllocator(const MinimalAllocator<U>&) noexcept {
    }

    T* allocate(std::size_t n) {
        return std::allocator<T>{}.allocate(n);
    }

    void deallocate(T* p, std::size_t n) noexcept {
        std::allocator<T>{}.deallocate(p, n);
    }

    // Все экземпляры делегируют совместимым std::allocator.
    template<class U>
    bool operator==(const MinimalAllocator<U>&) const noexcept {
        return true;
    }

    // В C++17 неравенство объявляем отдельно.
    template<class U>
    bool operator!=(const MinimalAllocator<U>& other) const noexcept {
        return !(*this == other);
    }
};

struct Item {
    int value;

    explicit Item(int v) : value(v) {
        std::printf("construct %d\n", value);
    }

    ~Item() {
        std::printf("destroy %d\n", value);
    }
};

// Один алгоритм для двух типов аллокаторов. Тип A выводится из аргумента.
template<class A>
void experiment(A& alloc) {
    using Traits = std::allocator_traits<A>;

    Item* p = Traits::allocate(alloc, 3);
    std::puts("storage for 3 Items");

    // В C++17 у std::allocator есть construct; у MinimalAllocator его нет.
    // Traits выбирает доступный метод либо использует placement new.
    Traits::construct(alloc, p, 10);
    Traits::construct(alloc, p + 1, 20);
    const int sum = p[0].value + p[1].value;

    // Уничтожаем только созданные объекты, возвращаем все три места.
    Traits::destroy(alloc, p + 1);
    Traits::destroy(alloc, p);
    Traits::deallocate(alloc, p, 3);
    std::puts("storage released");

    if (sum != 30) {
        throw std::runtime_error("unexpected Item values");
    }
}

int main() {
    std::allocator<Item> standard;
    MinimalAllocator<Item> minimal;

    // У MinimalAllocator нет объявления pointer: его выводит traits.
    using Traits = std::allocator_traits<MinimalAllocator<Item>>;
    static_assert(std::is_same_v<Traits::pointer, Item*>);
    static_assert(std::is_same_v<Traits::rebind_alloc<int>, MinimalAllocator<int>>);

    std::puts("std::allocator (C++17)");
    experiment(standard);

    std::puts("MinimalAllocator (no construct/destroy)");
    experiment(minimal);
}
