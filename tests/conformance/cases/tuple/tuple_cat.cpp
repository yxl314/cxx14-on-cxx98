#include "conformance_shim.hpp"
int main() {
    cf::tuple<int> a(1);
    cf::tuple<double> b(2.5);
    cf::tuple<int, double> c = cf::tuple_cat(a, b);
    std::cout << cf::get<0>(c) << " " << cf::get<1>(c) << "\n";
    return 0;
}
