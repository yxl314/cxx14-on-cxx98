#include "conformance_shim.hpp"
struct A { A() {} A(const A&) {} };
int main() {
    std::cout << cf::is_same<int, int>::value << " "
              << cf::is_copy_constructible<A>::value << " "
              << cf::is_nothrow_move_constructible<int>::value << "\n";
    return 0;
}
