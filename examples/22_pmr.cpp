#include <cstddef>
#include <iostream>
#include <memory_resource>
#include <stdexcept>
#include <vector>

// В отличие от assert, проверка выполняется и в Release-сборке.
inline void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int main() {
    alignas(int) std::byte buffer[1024];
    // Standard counterpart: no fallback to heap if the buffer runs out.
    std::pmr::monotonic_buffer_resource resource(
        buffer, sizeof(buffer), std::pmr::null_memory_resource());
    {
        std::pmr::vector<int> v(&resource);
        v.reserve(4);
        v.push_back(42);
        check(v.front() == 42, "pmr vector");
        std::cout << "pmr vector: " << v.front() << '\n';
    } // Destroy the vector before releasing its backing storage.
    resource.release();
    std::cout << "vector destroyed; resource released\n";
}
