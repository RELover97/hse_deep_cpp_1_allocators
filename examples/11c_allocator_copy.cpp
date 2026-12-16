#include <cstdio>
#include <memory>
#include <stdexcept>
#include <vector>

int main() {
    std::allocator<int> a;

    // Передаём экземпляр: vector хранит совместимый аллокатор.
    std::vector<int> v(a);

    // get_allocator() возвращает значение, то есть отдельную копию.
    auto b = v.get_allocator();

    if (!(a == b)) {
        throw std::runtime_error("allocator copy must compare equal");
    }
    std::puts("a == b: true");

    // Получаем отдельный блок (это НЕ память элементов v).
    // Объекты int в этом блоке не создаём.
    int* p = a.allocate(1);
    std::puts("a.allocate(1)");

    // Равенство гарантирует, что другая копия может вернуть этот блок.
    b.deallocate(p, 1);
    std::puts("b.deallocate(p, 1): OK");

    // vector сам управляет своими элементами и собственным блоком.
    v.push_back(7);
    std::printf("v.front() = %d\n", v.front());
}
