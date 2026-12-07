// D 类：C++20 std::to_address 不提供（C++14 无此接口；pointer_traits 只到
// pointer_to/rebind，见 pointer_traits 契约）。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching
#include <cxx14/memory/memory.hpp>

void case_to_address()
{
  int x = 1;
  int *p = &x;
  (void)cxx14::to_address(p); // NEG-LINE
}
