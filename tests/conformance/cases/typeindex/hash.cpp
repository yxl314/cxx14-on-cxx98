#include "conformance_shim.hpp"
int main() {
    cf::hash<cf::type_index> h;
    cf::type_index t(typeid(int));
    std::cout << (h(t) == h(t)) << "\n";
    return 0;
}
