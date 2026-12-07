// D 类：C++17 std::destroy_at 不提供（memory 公开头只提供 C++98 口径的
// destroy(first,last)/destroy_n；C++17 新接口整体不做，见 memory.hpp 头注释）。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching|no type named
#include <cxx14/memory/memory.hpp>

void case_destroy_at()
{
  int x = 1;
  cxx14::destroy_at(&x); // NEG-LINE
}
