#include "conformance_shim.hpp"
int main() {
    std::cout << sizeof(cf::int8_t) << sizeof(cf::int16_t) << sizeof(cf::int32_t)
              << sizeof(cf::int64_t) << " " << (cf::intmax_t)0 << "\n";
    return 0;
}
