#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <vector>

// Найденный товар: идентификатор, категория и цена в рублях.
struct Record {
    int id;
    int category;
    int price;
};

int main() {
    // Поиск уже выполнен. На входе — шесть товаров из трёх категорий:
    // 0 — периферия, 1 — мониторы, 2 — комплектующие.
    const std::vector<Record> input{
        {101, 0, 4000}, {102, 1, 25000}, {103, 0, 2000},
        {104, 2, 8000}, {105, 1, 18000}, {106, 2, 20000}
    };

    // 1. Создаём по одному пустому вектору на категорию.
    std::vector<std::vector<Record>> lists(3);

    // 2. Считаем, сколько товаров попадёт в каждую категорию.
    std::array<std::size_t, 3> counts{};
    for (const Record& r : input) {
        ++counts[r.category];
    }

    // 3. Заранее готовим место. size() остаётся нулём.
    for (std::size_t c = 0; c < lists.size(); ++c) {
        lists[c].reserve(counts[c]);
    }

    // 4. Раскладываем товары по категориям без роста ёмкости.
    for (const Record& r : input) {
        lists[r.category].push_back(r);
    }

    // 5. Сортируем каждую группу по цене, при равенстве — по id.
    for (auto& list : lists) {
        std::sort(list.begin(), list.end(), [](const Record& a, const Record& b) {
            if (a.price != b.price) {
                return a.price < b.price;
            }
            return a.id < b.id;
        });
    }

    // 6. Печатаем готовый ответ покупателю: id и цену каждого товара.
    for (std::size_t c = 0; c < lists.size(); ++c) {
        std::cout << "category " << c << ':';
        for (const Record& r : lists[c]) {
            std::cout << ' ' << r.id << ':' << r.price;
        }
        std::cout << '\n';
    }

    // Проверяем результат для фиксированного демонстрационного входа.
    if (lists[0].size() != 2 || lists[1].size() != 2 || lists[2].size() != 2 ||
        lists[0][0].id != 103 || lists[0][1].id != 101 ||
        lists[1][0].id != 105 || lists[1][1].id != 102 ||
        lists[2][0].id != 104 || lists[2][1].id != 106) {
        throw std::runtime_error("unexpected search result");
    }
}
