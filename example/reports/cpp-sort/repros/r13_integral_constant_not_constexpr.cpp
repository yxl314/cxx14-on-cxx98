#include <cxx14/cxx14.hpp>

template<bool B> struct S {};
struct Tr { typedef cxx14::integral_constant<bool, true> is_x; };
S<Tr::is_x{}()> s;
int main() {}
