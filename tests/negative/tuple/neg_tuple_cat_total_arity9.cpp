// B 类边界：tuple_cat 结果元数上限 8（8 元 + 1 元 = 9 无重载）。
// NEG-EXPECT: no matching function|no type named
#include <cxx14/tuple/tuple.hpp>

void case_cat_arity9()
{
  cxx14::tuple<int, int, int, int, int, int, int, int> a(1, 2, 3, 4, 5, 6, 7,
                                                          8);
  cxx14::tuple<int> b(9);
  (void)cxx14::tuple_cat(a, b); // NEG-LINE
}
