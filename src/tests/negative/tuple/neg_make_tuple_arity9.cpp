// B 类边界：make_tuple 上限 8 元（9 个实参无重载）。
// NEG-EXPECT: no matching function|no type named|too many arguments
#include <cxx14/tuple/tuple.hpp>

void case_make_tuple_9()
{
  (void)cxx14::make_tuple(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE
}
