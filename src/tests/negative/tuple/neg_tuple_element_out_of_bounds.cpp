// A 类约束（[tuple.helper] 20.4.2.5）：tuple_element<I, tuple> 的 I 越界必须硬错。
// NEG-EXPECT: no type named|static assertion|index_out_of_bounds|incomplete type|implicit instantiation of undefined template
#include <cxx14/tuple/tuple.hpp>

void case_element_oob()
{
  typedef cxx14::tuple<int> T;
  typedef cxx14::tuple_element<3, T>::type bad; // NEG-LINE
  (void)sizeof(bad);
}
