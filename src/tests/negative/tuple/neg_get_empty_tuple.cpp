// A 类约束（[tuple.elem]）：空 tuple 无元素，get<0> 必须硬错。
// NEG-EXPECT: no matching function|static assertion|index_out_of_bounds|not a function template|implicit instantiation of undefined template
#include <cxx14/tuple/tuple.hpp>

void case_get_empty()
{
  cxx14::tuple<> t;
  (void)cxx14::get<0>(t); // NEG-LINE
}
