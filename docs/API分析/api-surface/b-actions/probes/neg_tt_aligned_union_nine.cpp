#include <cxx14/type_traits/type_traits.hpp>
int main() { return (int)sizeof(typename cxx14::aligned_union<1,int,int,int,int,int,int,int,int,int>::type); }
