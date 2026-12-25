#include "conformance_shim.hpp"
int main() {
    cf::allocator<int> a;
    int* p = a.allocate(1);
    *p = 9;
    std::cout << *p << "\n";
    a.deallocate(p, 1);
    return 0;
}
