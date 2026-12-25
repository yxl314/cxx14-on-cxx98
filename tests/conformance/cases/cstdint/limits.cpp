#include "conformance_shim.hpp"
int main() {
    std::cout << (cf::int8_t(-1) < 0) << " " << (cf::uint8_t(255) == 255) << "\n";
    return 0;
}
