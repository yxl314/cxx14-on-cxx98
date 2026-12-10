// B1 绕行可行性：改 ::value 即可（移植 compat 层用 constexpr 派生类型覆盖）
#include <cxx14/cxx14.hpp>
constexpr bool ok1 = cxx14::true_type::value;
static_assert(ok1, "");
int main() { return 0; }
