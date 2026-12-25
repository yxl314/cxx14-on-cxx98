#include "conformance_shim.hpp"
int main() {
    cf::bitset<16> b;
    b.set(1); b.set(3);
    std::cout << b.count() << " " << b.test(3) << " " << b.to_ulong() << "\n";
    return 0;
}
