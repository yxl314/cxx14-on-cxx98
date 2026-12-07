// B 类边界（docs/cxx14差分-02-STL.md：tuple_cat 只提供 1~2 个源）：
// 3 源 tuple_cat 必须硬错。
// NEG-EXPECT: no matching function|no type named
#include <cxx14/tuple/tuple.hpp>

void case_cat_three()
{
  cxx14::tuple<int> a(1), b(2), c(3);
  (void)cxx14::tuple_cat(a, b, c); // NEG-LINE
}
