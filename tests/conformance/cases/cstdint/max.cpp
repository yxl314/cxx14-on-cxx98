#include "conformance_shim.hpp"
int main() {
    std::cout << (cf::intmax_t(-5) < 0) << " " << sizeof(cf::intmax_t) << "\n";
    return 0;
}
