#include "conformance_shim.hpp"
int main() {
    cf::tuple<int, double, char> t(1, 2.5, 'a');
    std::cout << cf::get<0>(t) << " " << cf::get<1>(t) << " "
              << cf::tuple_size<cf::tuple<int, double, char> >::value << "\n";
    return 0;
}
