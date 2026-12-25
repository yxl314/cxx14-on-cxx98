#include "conformance_shim.hpp"
int main() {
    cf::vector<int> v;
    cf::back_insert_iterator<cf::vector<int> > it(v);
    *it = 1;
    *it = 2;
    std::cout << v.size() << " " << v[0] << v[1] << "\n";
    return 0;
}
