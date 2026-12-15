#include <cxx14/type_traits/type_traits.hpp>
struct S { S(int,int,int,int,int,int,int,int,int) {} };
int main() { return (int)cxx14::is_constructible<S,int,int,int,int,int,int,int,int,int>::value; }
