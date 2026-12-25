#include "conformance_shim.hpp"
int main() {
    cf::vector<int> v;
    v.push_back(1);
    v.emplace_back(2);
    std::cout << v.size() << " " << v[0] << " " << v[1] << "\n";
    return v.size() == 2 ? 0 : 1;
}
