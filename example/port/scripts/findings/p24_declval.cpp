#include <cxx14/cxx14.hpp>
#include <type_traits>
struct S { void f() &&; };
int main(){ static_assert(std::is_same<decltype(cxx14::declval<S>()), S&&>::value, "declval 应为 T&&"); return 0; }
