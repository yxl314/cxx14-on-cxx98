#include "conformance_shim.hpp"
int main() {
    std::cout << (sizeof(cf::max_align_t) >= sizeof(double)) << "\n";
    return 0;
}
