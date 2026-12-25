#include "conformance_shim.hpp"
int main() {
    int a[] = {1, 3, 3, 5};
    int* p = cf::lower_bound(a, a + 4, 3);
    int* q = cf::upper_bound(a, a + 4, 3);
    std::cout << (p - a) << " " << (q - a) << "\n";
    return 0;
}
