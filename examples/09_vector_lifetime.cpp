#include <iostream>
#include <stdexcept>
#include <vector>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// A ticket can only be created with a number. The messages let us
// distinguish the allocation of storage from the construction of elements.
struct Ticket {
    int id;
    static inline int live = 0;

    explicit Ticket(int number) : id(number) {
        ++live;
        std::cout << "constructor " << id << '\n';
    }

    Ticket(const Ticket& other) : Ticket(other.id) {
    }

    ~Ticket() {
        --live;
        std::cout << "destructor " << id << '\n';
    }
};

int main() {
    std::vector<Ticket> v;
    // Reserve room for future tickets, but do not construct any of them.
    v.reserve(8);
    const auto capacity = v.capacity();
    check(v.empty() && capacity >= 8 && Ticket::live == 0, "storage only");
    std::cout << "reserve: size=" << v.size() << ", capacity=" << capacity << '\n';

    // Create exactly one ticket in the reserved storage.
    v.emplace_back(7);
    check(v.size() == 1 && v[0].id == 7 && Ticket::live == 1, "one ticket");
    check(v.capacity() == capacity, "no new storage needed");
    std::cout << "emplace_back: size=" << v.size() << '\n';

    // clear destroys the ticket but keeps the capacity for future insertions.
    v.clear();
    check(v.empty() && v.capacity() == capacity && Ticket::live == 0, "clear keeps storage");
    std::cout << "clear: size=" << v.size() << ", capacity=" << v.capacity() << '\n';
    // The vector's destructor will return the reserved storage.
}
