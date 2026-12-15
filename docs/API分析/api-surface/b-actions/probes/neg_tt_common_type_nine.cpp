#include <cxx14/type_traits/type_traits.hpp>
int main() { return (int)sizeof(typename cxx14::common_type<int,int,int,int,int,int,int,int,int>::type); }
