#include "conformance_shim.hpp"
int main() {
    cf::unique_ptr<int> p(new int(5));
    cf::unique_ptr<int> q(cf::move(p));
    std::cout << *q << " " << (p.get() == 0) << "\n";
    q.reset();
    return 0;
}
