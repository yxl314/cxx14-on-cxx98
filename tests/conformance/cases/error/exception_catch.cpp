#include "conformance_shim.hpp"
int main() {
    try { throw cf::runtime_error("x"); }
    catch (const cf::exception& e) { std::cout << (e.what()[0] == 'x') << "\n"; }
    return 0;
}
