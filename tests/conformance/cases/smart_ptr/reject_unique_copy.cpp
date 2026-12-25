#include "conformance_shim.hpp"
int main() {
    cf::unique_ptr<int> p(new int(1));
    cf::unique_ptr<int> q = p;
    (void)q;
    return 0;
}
