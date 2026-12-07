// A 类约束（N4140 [default.allocator] allocator<void> 特化只提供类型与
// rebind，不提供 allocate/address/construct/destroy 等成员）：
// 对 allocator<void> 调用 allocate 必须编译失败。
// NEG-EXPECT: no member named|has no member|is not a member
#include <cxx14/memory/memory.hpp>

void case_void_allocator_allocate()
{
  cxx14::allocator<void> a;
  (void)a.allocate(1); // NEG-LINE
}
