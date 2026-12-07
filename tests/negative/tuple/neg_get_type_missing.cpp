// A 类约束（[tuple.elem] 20.4.2.6/4）：get<T> 要求 T 在 tuple 中恰出现一次；
// 缺失类型必须硬错。
// NEG-EXPECT: no matching function|no type named|static assertion|not a function template
#include <cxx14/tuple/tuple.hpp>

void case_get_type_missing()
{
  cxx14::tuple<int, double> t(1, 2.5);
  (void)cxx14::get<char>(t); // NEG-LINE
}
