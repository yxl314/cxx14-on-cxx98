#include "conformance_shim.hpp"
int main() {
    cf::bitset<8> b(5);
    std::cout << b.count() << " " << b[0] << " " << b[2] << "\n";
    return 0;
}
