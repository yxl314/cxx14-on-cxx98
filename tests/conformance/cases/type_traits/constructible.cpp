#include "conformance_shim.hpp"
struct A { A(int) {} A(const A&) {} };
struct B { B() {} };
int main() {
    std::cout << cf::is_constructible<A, int>::value << " "
              << cf::is_constructible<B, int>::value << " "
              << cf::is_assignable<A&, A>::value << "\n";
    return 0;
}
