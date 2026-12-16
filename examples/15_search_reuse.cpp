#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

namespace shop {

// Запись уже найденного товара. Цена в целых рублях; id уникален в запросе.
// Названия остаются в каталоге: сами Record не выделяют память.
struct Record {
    int id;
    int category;
    int price;
    bool operator==(const Record& other) const noexcept {
        return id == other.id && category == other.category && price == other.price;
    }
};
using Query = std::vector<Record>;
inline constexpr std::size_t category_count = 128;
inline constexpr std::size_t query_count = 64;
inline constexpr std::size_t large_categories = 8;
inline constexpr std::size_t large_size = 512;
inline constexpr std::size_t small_size = 8;
inline constexpr std::size_t records_per_query =
    large_categories * large_size + (category_count - large_categories) * small_size;

// Три категории: периферия (0), мониторы (1), комплектующие (2).
inline Query sample_query() {
    return {{101, 0, 4000}, {102, 1, 25000}, {103, 0, 2000},
            {104, 2, 8000}, {105, 1, 18000}, {106, 2, 20000}};
}

// Синтетическая нагрузка, не данные реального магазина. В каждом запросе
// 5056 товаров, но разные категории популярны в разных запросах.
// Вход подготавливается заранее и не включается в замеры.
inline std::vector<Query> make_queries() {
    std::vector<Query> queries(query_count);
    for (std::size_t q = 0; q < query_count; ++q) {
        auto& input = queries[q];
        input.reserve(records_per_query);
        for (std::size_t c = 0; c < category_count; ++c) {
            const bool large = (c + category_count - (q * large_categories) % category_count)
                               % category_count < large_categories;
            const std::size_t n = large ? large_size : small_size;
            for (std::size_t i = 0; i < n; ++i) {
                input.push_back({static_cast<int>(input.size() + 1), static_cast<int>(c),
                                 100 + static_cast<int>((i * 13 + c * 71 + q) % 5000)});
            }
        }
        // Вход — плоский список, не готовые группы; порядок поиска произволен.
        std::reverse(input.begin(), input.end());
    }
    return queries;
}

// Один алгоритм для обоих типов vector. lists уже содержит по одному
// пустому или переиспользуемому внутреннему вектору на категорию.
template<class Lists>
std::size_t prepare(const Query& input, Lists& lists) {
    if (lists.size() > category_count) {
        throw std::invalid_argument("too many categories");
    }
    std::array<std::size_t, category_count> counts{};
    // Первый проход: считаем размеры групп, чтобы reserve вызвать один раз.
    for (const Record& r : input) {
        if (r.category < 0 || static_cast<std::size_t>(r.category) >= lists.size()) {
            throw std::invalid_argument("invalid category");
        }
        ++counts[static_cast<std::size_t>(r.category)];
    }
    std::size_t requests = 0;
    for (std::size_t c = 0; c < lists.size(); ++c) {
        lists[c].clear(); // Уничтожаем элементы, но оставляем capacity.
        requests += counts[c] > lists[c].capacity();
        lists[c].reserve(counts[c]); // Место, а не новые объекты Record.
    }
    // Второй проход: копируем каждую запись в вектор её категории.
    for (const Record& r : input) {
        lists[static_cast<std::size_t>(r.category)].push_back(r);
    }
    // sort переставляет целые записи. При одинаковой цене — по id.
    for (auto& list : lists) {
        std::sort(list.begin(), list.end(), [](const Record& a, const Record& b) {
            if (a.price != b.price) {
                return a.price < b.price;
            }
            return a.id < b.id;
        });
    }
    return requests;
}

// В маленьком примере действительно печатаем все группы.
template<class Lists>
void print(const Lists& lists) {
    for (std::size_t c = 0; c < lists.size(); ++c) {
        std::cout << "category " << c << ':';
        for (const Record& r : lists[c]) {
            std::cout << ' ' << r.id << ':' << r.price;
        }
        std::cout << '\n';
    }
}

template<class Lists>
bool sample_ok(const Lists& lists) {
    return lists.size() == 3 && lists[0].size() == 2 && lists[1].size() == 2
        && lists[2].size() == 2 && lists[0][0] == Record{103, 0, 2000}
        && lists[0][1] == Record{101, 0, 4000}
        && lists[1][0] == Record{105, 1, 18000}
        && lists[1][1] == Record{102, 1, 25000}
        && lists[2][0] == Record{104, 2, 8000}
        && lists[2][1] == Record{106, 2, 20000};
}

// Вместо сетевой отправки в бенчмарке читаем все записи и вычисляем
// контрольное число. Беззнаковое переполнение определено по модулю 2^64.
template<class Lists>
std::uint64_t consume(const Lists& lists, std::uint64_t hash) {
    for (const auto& list : lists) {
        hash = hash * 131 + list.size();
        for (const Record& r : list) {
            hash = hash * 131 + static_cast<unsigned>(r.id);
            hash = hash * 131 + static_cast<unsigned>(r.category);
            hash = hash * 131 + static_cast<unsigned>(r.price);
        }
    }
    return hash;
}

template<class Lists>
std::size_t capacity_bytes(const Lists& lists) {
    std::size_t bytes = 0;
    for (const auto& list : lists) {
        bytes += list.capacity() * sizeof(Record);
    }
    return bytes;
}

struct Stats {
    std::uint64_t checksum = 0;
    std::size_t requests = 0;
    std::size_t peak_bytes = 0;
};

inline Stats fresh(const std::vector<Query>& queries) {
    Stats stats;
    std::vector<std::vector<Record>> lists;
    lists.reserve(category_count); // Внешний vector не измеряем.
    for (const Query& input : queries) {
        lists.resize(category_count); // Новые пустые внутренние векторы.
        stats.requests += prepare(input, lists);
        stats.peak_bytes = std::max(stats.peak_bytes, capacity_bytes(lists));
        stats.checksum = consume(lists, stats.checksum);
        lists.clear(); // Все внутренние векторы уничтожаются.
    }
    return stats;
}

inline Stats reuse(const std::vector<Query>& queries) {
    Stats stats;
    std::vector<std::vector<Record>> lists(category_count);
    for (const Query& input : queries) {
        stats.requests += prepare(input, lists); // clear + reserve внутри.
        stats.peak_bytes = std::max(stats.peak_bytes, capacity_bytes(lists));
        stats.checksum = consume(lists, stats.checksum);
    }
    return stats;
}

} // namespace shop

int main() {
    const auto queries = shop::make_queries();
    const auto fresh = shop::fresh(queries);
    const auto reuse = shop::reuse(queries);
    check(fresh.checksum == reuse.checksum, "same lists");
    check(fresh.requests == shop::query_count * shop::category_count,
          "one reserve request per category per query");
    std::cout << "fresh: requests=" << fresh.requests
              << " peak capacity bytes=" << fresh.peak_bytes << '\n';
    std::cout << "reuse: requests=" << reuse.requests
              << " peak capacity bytes=" << reuse.peak_bytes << '\n';
}
