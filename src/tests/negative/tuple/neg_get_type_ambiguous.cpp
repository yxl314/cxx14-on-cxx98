// A 类约束（[tuple.elem] 20.4.2.6/4）：get<T> 要求 T 恰出现一次；
// 出现两次必须硬错（歧义拒绝）。
// NEG-EXPECT: no matching function|static assertion|ambiguous|not a function template
#include <cxx14/tuple/tuple.hpp>

void case_get_type_ambiguous()
{
  cxx14::tuple<int, int> t(1, 2);
  (void)cxx14::get<int>(t); // NEG-LINE
}
