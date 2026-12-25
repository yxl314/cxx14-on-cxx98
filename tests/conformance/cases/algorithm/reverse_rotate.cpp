#include "conformance_shim.hpp"
int main() {
    int a[] = {1, 2, 3, 4};
    cf::reverse(a, a + 4);
    cf::rotate(a, a + 2, a + 4);
    std::cout << a[0] << a[1] << a[2] << a[3] << "\n";
    return 0;
}
