#include "conformance_shim.hpp"
int main() {
    cf::tuple<int, char> t(3, 'a');
    int x = 0; char c = 0;
    cf::tie(x, c) = t;
    std::cout << x << " " << c << "\n";
    return 0;
}
