#include "conformance_shim.hpp"
struct X { char c; double d; };
int main() {
    std::cout << cf::alignment_of<X>::value << " " << cf::is_standard_layout<X>::value
              << " " << cf::is_trivial<X>::value << "\n";
    return 0;
}
