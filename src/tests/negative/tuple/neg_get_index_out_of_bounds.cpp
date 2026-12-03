// A 类约束（[tuple.elem] 20.4.2.6 / [tuple.helper]）：get<I> 的 I 必须 < tuple_size，
// 越界必须硬错（SFINAE 友好/诊断属实现质量）。
// NEG-EXPECT: no matching function|static assertion|index_out_of_bounds|not a function template|implicit instantiation of undefined template
#include <cxx14/tuple/tuple.hpp>

void case_get_oob()
{
  cxx14::tuple<int, int> t(1, 2);
  (void)cxx14::get<3>(t); // NEG-LINE
}
