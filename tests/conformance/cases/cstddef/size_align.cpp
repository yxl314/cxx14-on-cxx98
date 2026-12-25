#include "conformance_shim.hpp"
int main() {
    std::cout << sizeof(cf::size_t) << " " << (cf::max_align_t*)0 << "\n";
    return 0;
}
