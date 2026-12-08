// GAP-10: cxx14::swap 泛型重载只覆盖类类型；标量/指针需继续用 std::swap。
#include <cxx14/cxx14.hpp>
int main() { int a = 1, b = 2; cxx14::swap(a, b); (void)a; }
