#include "conformance_shim.hpp"
int main() {
    cf::hash<int> h;
    std::cout << (h(7) == h(7)) << "\n";
    return 0;
}
