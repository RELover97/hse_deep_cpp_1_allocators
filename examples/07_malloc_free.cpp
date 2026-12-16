#include <cstdlib>
#include <iostream>
#include <new>

int main() {
    // malloc получает сырые байты, не вызывает конструкторы C++.
    void* first = std::malloc(16);
    if (first == nullptr) {
        throw std::bad_alloc{};
    }
    std::cout << "first block: " << first << '\n';
    // Возвращаем именно этот блок. После free не используем first.
    std::free(first);
    first = nullptr;

    // Новый запрос может получить тот же адрес, но это не гарантируется.
    void* second = std::malloc(16);
    if (second == nullptr) {
        throw std::bad_alloc{};
    }
    std::cout << "second block: " << second << '\n';
    std::free(second);
    // Адреса иллюстрируют поведение библиотеки, а не число обращений к ОС.
}
