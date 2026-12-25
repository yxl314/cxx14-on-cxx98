#include "conformance_shim.hpp"
int main() {
    cf::vector<int> v; v.push_back(1); v.push_back(2); v.push_back(3);
    cf::vector<int>::iterator it = v.begin();
    cf::advance(it, 2);
    std::cout << *it << " " << cf::distance(v.begin(), it) << "\n";
    return 0;
}
