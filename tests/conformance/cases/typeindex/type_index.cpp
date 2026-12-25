#include "conformance_shim.hpp"
int main() {
    cf::type_index a(typeid(int));
    cf::type_index b(typeid(int));
    cf::type_index c(typeid(double));
    std::cout << (a == b) << " " << (a == c) << " " << (a.name()[0] != 0) << "\n";
    return 0;
}
