#include "conformance_shim.hpp"
int main() {
    cf::promise<int> p;
    cf::future<int> f = p.get_future();
    p.set_value(7);
    std::cout << f.get() << "\n";
    return 0;
}
