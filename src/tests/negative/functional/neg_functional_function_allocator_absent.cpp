// 负向测试（D 类：function 的 allocator 扩展在 C++14 已废弃、C++17 移除；
// 本库按 D 类不提供 allocator_arg/allocator 构造）。
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (allocator_arg|allocator_type|no match|no matching function|not a member|no member)
  // NEG-LINE: function 不提供 allocator_arg_t/allocator 构造
  cxx14::function<int()> __f(cxx14::allocator_arg, cxx14::allocator<int>());
  return __f ? 1 : 0;
}
