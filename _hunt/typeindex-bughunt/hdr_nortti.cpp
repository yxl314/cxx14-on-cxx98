// -fno-rtti 编译头（不写 typeid）：头本身必须可用
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>
#include <cstddef>
int main() { return (int)sizeof(cxx14::type_index) == (int)sizeof(void*) ? 0 : 1; }
