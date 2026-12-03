// D 类：C++20 std::uses_allocator_construction_args 不提供
// （uses-allocator 构造实参选择是 C++20 接口；本库只提供 C++14 的
// uses_allocator 特征与 allocator_arg 标签）。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching
#include <cxx14/memory/memory.hpp>

struct UaType
{
  typedef cxx14::allocator<int> allocator_type;
};

void case_uses_allocator_construction_args()
{
  cxx14::uses_allocator_construction_args<UaType>( // NEG-LINE
      cxx14::allocator<int>());
}
