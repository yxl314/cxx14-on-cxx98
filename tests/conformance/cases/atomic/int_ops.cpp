#include "conformance_shim.hpp"
int main() {
    cf::atomic<int> a(1);
    a.fetch_add(2);
    a.fetch_sub(1);
    std::cout << a.load() << "\n";
    return 0;
}
