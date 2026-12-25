#include "conformance_shim.hpp"
int main() {
    cf::mutex m;
    int v = 0;
    { cf::lock_guard<cf::mutex> lk(m); v = 3; }
    std::cout << v << "\n";
    return 0;
}
