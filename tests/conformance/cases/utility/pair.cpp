#include "conformance_shim.hpp"
int main() {
    cf::pair<int, int> p = cf::make_pair(2, 3);
    int t = p.first; p.first = p.second; p.second = t;
    std::cout << p.first << " " << p.second << "\n";
    return 0;
}
