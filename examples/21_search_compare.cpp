#include <algorithm>
#include <array>
#include <chrono>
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

namespace {
using shop::Record;
using shop::Query;
using shop::Stats;
using List = std::vector<Record, LinearAllocator<Record>>;

Stats linear(const std::vector<Query>& queries) {
    // 5056 * 12 = 60672 Б в проверенной реализации. Не универсальный размер.
    alignas(Record) std::byte buffer[64 * 1024];
    LinearArena arena(buffer, sizeof(buffer));
    Stats stats;
    std::vector<List> lists;
    lists.reserve(shop::category_count);
    for (const Query& input : queries) {
        for (std::size_t c = 0; c < shop::category_count; ++c) {
            lists.emplace_back(LinearAllocator<Record>{arena});
        }
        shop::prepare(input, lists);
        stats.requests += arena.allocations();
        stats.peak_bytes = std::max(stats.peak_bytes, arena.used());
        stats.checksum = shop::consume(lists, stats.checksum);
        lists.clear(); // Деструкторы внутренних vector выполняются здесь.
        arena.reset(); // Память всех списков вновь доступна.
    }
    return stats;
}

template<class Function>
Stats measure(const char* label, Function fn, const std::vector<Query>& queries) {
    // Медиана пяти запусков; подготовка входа и печать вне измерения.
    std::array<double, 5> times{};
    Stats result;
    for (auto& time : times) {
        const auto start = std::chrono::steady_clock::now();
        result = fn(queries);
        const auto stop = std::chrono::steady_clock::now();
        time = std::chrono::duration<double, std::milli>(stop - start).count();
    }
    std::sort(times.begin(), times.end());
    std::cout << label << ": requests=" << result.requests
              << " peak_bytes=" << result.peak_bytes
              << " median_ms=" << times[2] << '\n';
    return result;
}
} // namespace

int main() {
    const auto queries = shop::make_queries();
    const auto fresh = measure("fresh", shop::fresh, queries);
    const auto reuse = measure("reuse", shop::reuse, queries);
    const auto arena = measure("arena", linear, queries);
    check(fresh.checksum == reuse.checksum && fresh.checksum == arena.checksum,
          "same ordered records");
    check(arena.requests == fresh.requests, "same logical requests");
    check(arena.peak_bytes <= 64 * 1024, "bounded scratch storage");
    std::cout << "checksum=" << arena.checksum << '\n';
}
