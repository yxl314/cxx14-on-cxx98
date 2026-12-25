#include "conformance_shim.hpp"
int main() {
    cf::vector<int> v; v.push_back(3); v.push_back(1); v.push_back(2);
    cf::sort(v.begin(), v.end());
    std::cout << v[0] << v[1] << v[2] << " "
              << (cf::find(v.begin(), v.end(), 2) != v.end()) << "\n";
    return 0;
}
