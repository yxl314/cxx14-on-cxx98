#include "conformance_shim.hpp"
int main() {
    cf::shared_ptr<int> p(new int(7));
    cf::shared_ptr<int> q = p;
    std::cout << *p << " " << p.use_count() << " " << (p == q) << "\n";
    q.reset();
    std::cout << p.use_count() << "\n";
    return 0;
}
