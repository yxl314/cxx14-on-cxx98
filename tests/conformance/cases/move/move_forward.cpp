#include "conformance_shim.hpp"
int main() {
    int a = 5;
    int b = cf::move(a);
    std::cout << b << "\n";
    return 0;
}
