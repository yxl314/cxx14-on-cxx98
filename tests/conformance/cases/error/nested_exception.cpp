#include "conformance_shim.hpp"
struct E : cf::runtime_error { E() : cf::runtime_error("e") {} };
int main() {
    try {
        try { throw E(); }
        catch (...) { cf::throw_with_nested(cf::runtime_error("wrap")); }
    } catch (const cf::exception& e) {
        std::cout << (e.what()[0] == 'w') << "\n";
    }
    return 0;
}
