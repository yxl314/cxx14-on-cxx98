#include "conformance_shim.hpp"
int main() {
    cf::atomic<int> a(1);
    int expected = 1;
    bool ok = a.compare_exchange_strong(expected, 2);
    std::cout << ok << " " << a.load() << "\n";
    return 0;
}
