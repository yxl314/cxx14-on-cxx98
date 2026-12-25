#include "conformance_shim.hpp"
struct S { int v; S(int x) : v(x) {} };
int main() {
    S a(1), b(2);
    cf::swap(a, b);
    std::cout << a.v << " " << b.v << "\n";
    return 0;
}
