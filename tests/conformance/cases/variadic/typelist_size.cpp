#include <cxx14/cxx14.hpp>
#include <iostream>
int main() {
    typedef cxx14::typelist<int, cxx14::typelist<double> > TL;
    std::cout << cxx14::tuple_size<TL>::value << "\n";
    return 0;
}
