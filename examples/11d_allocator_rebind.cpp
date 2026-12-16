#include <cstddef>
#include <cstdio>
#include <list>
#include <memory>
#include <stdexcept>
#include <type_traits>

// Минимальный аллокатор, дополненный диагностикой для эксперимента.
// Собственного буфера нет: все экземпляры используют std::allocator.
template<class T>
struct MinimalAllocator {
    using value_type = T;

    // Другой тип элементов, та же стратегия выделения памяти.
    template<class U>
    struct rebind {
        using other = MinimalAllocator<U>;
    };

    MinimalAllocator() noexcept = default;

    // Преобразование из аллокатора ДРУГОГО типа.
    // Состояния нет, поэтому копировать поля не нужно.
    template<class U>
    MinimalAllocator(const MinimalAllocator<U>&) noexcept {
        std::printf("convert: sizeof(U)=%zu, sizeof(T)=%zu\n",
                    sizeof(U), sizeof(T));
    }

    T* allocate(std::size_t n) {
        std::printf("allocate: %zu x %zu bytes\n", n, sizeof(T));
        return std::allocator<T>{}.allocate(n);
    }

    void deallocate(T* p, std::size_t n) noexcept {
        std::printf("deallocate: %zu x %zu bytes\n", n, sizeof(T));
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

// Упрощённая модель узла, НЕ внутренний тип std::list.
struct Node {
    Node* prev;
    int value;
    Node* next;
};

int main() {
    MinimalAllocator<int> a;

    std::puts("1. Rebind: choose the type");
    using NodeAllocator = MinimalAllocator<int>::rebind<Node>::other;
    using Traits = std::allocator_traits<MinimalAllocator<int>>;
    static_assert(std::is_same_v<NodeAllocator, Traits::rebind_alloc<Node>>);
    static_assert(std::is_same_v<NodeAllocator::rebind<int>::other,
                                 MinimalAllocator<int>>);

    // rebind выбирает тип; конструктор создаёт экземпляр этого типа.
    NodeAllocator b(a);
    MinimalAllocator<int> copy(a);
    std::printf("a == copy: %s; a != copy: %s\n",
                a == copy ? "true" : "false", a != copy ? "true" : "false");
    std::printf("a == b: %s; a != b: %s\n",
                a == b ? "true" : "false", a != b ? "true" : "false");
    if (!(a == copy && !(a != copy) && a == b && !(a != b))) {
        throw std::runtime_error("incompatible allocators");
    }

    // Выделение и возврат выполняет аллокатор для Node, не для int.
    Node* p = b.allocate(1);
    b.deallocate(p, 1);  // Node не создавали, деструктор не нужен.

    std::puts("2. Real std::list");
    std::list<int, MinimalAllocator<int>> list(a);
    list.push_back(7);

    if (list.front() != 7) {
        throw std::runtime_error("unexpected list element");
    }
    // list сам уничтожит элемент и вернёт память своего узла.
}
