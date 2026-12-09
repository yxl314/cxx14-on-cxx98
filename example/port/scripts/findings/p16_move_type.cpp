#include <cxx14/cxx14.hpp>
#include <type_traits>
#include <utility>
int main(){ int x = 1; static_assert(std::is_same<decltype(cxx14::move(x)), int&&>::value, "cxx14::move 不是 T&&"); return 0; }
