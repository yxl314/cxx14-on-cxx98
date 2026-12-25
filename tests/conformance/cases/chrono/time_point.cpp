#include "conformance_shim.hpp"
int main() {
    cf::chrono::system_clock::time_point t;
    cf::chrono::system_clock::duration d = t.time_since_epoch();
    std::cout << (d.count() == 0) << "\n";
    return 0;
}
