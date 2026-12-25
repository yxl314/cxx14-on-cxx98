#include "conformance_shim.hpp"
int add(int a, int b) { return a + b; }
int main() {
    cf::function<int(int)> f = cf::bind(add, 2, cf::placeholders::_1);
    std::cout << f(5) << "\n";
    return 0;
}
