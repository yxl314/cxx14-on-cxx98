#include "conformance_shim.hpp"
struct S { char c; int i; };
int main() {
    std::cout << (offsetof(S, i) > 0) << "\n";
    return 0;
}
