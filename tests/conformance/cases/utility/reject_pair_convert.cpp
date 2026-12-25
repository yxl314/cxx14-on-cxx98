#include "conformance_shim.hpp"
int main() {
    cf::pair<int, int> p = cf::make_pair(1, 2);
    cf::pair<int*, int*> q = p;
    (void)q;
    return 0;
}
