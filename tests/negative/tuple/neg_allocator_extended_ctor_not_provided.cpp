// C 类（allocator-extended tuple 构造是 C++11 uses_allocator 设施；
// tuple.hpp 头注释明确“本轮跳过并在矩阵记录”）：allocator_arg 构造必须不存在。
// NEG-EXPECT: no matching function|no member named|cannot convert|no matching constructor
#include <cxx14/memory/memory.hpp>
#include <cxx14/tuple/tuple.hpp>

void case_alloc_ctor()
{
  cxx14::allocator<int> a;
  cxx14::tuple<int> t(cxx14::allocator_arg, a, 1); // NEG-LINE
  (void)t;
}
