#include "conformance_shim.hpp"
struct A { int f() const { return 1; } };
int main() {
    std::cout << sizeof(cf::declval<A>().f()) << "\n";
    return 0;
}
