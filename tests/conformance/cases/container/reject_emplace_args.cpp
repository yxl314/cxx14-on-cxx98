#include "conformance_shim.hpp"
int main() {
    cf::vector<int> v;
    v.emplace_back(1, 2);
    (void)v;
    return 0;
}
