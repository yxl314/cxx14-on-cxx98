#include "conformance_shim.hpp"
int main() {
    int x = 3;
    std::cout << (cf::addressof(x) == &x) << "\n";
    return 0;
}
