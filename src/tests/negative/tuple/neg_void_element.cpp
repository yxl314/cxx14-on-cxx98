// A 类约束：tuple 元素不能是 void（无法存储/构造）。
// NEG-EXPECT: forming reference to void|reference to void|no matching function|no type named|cannot form a reference to
#include <cxx14/tuple/tuple.hpp>

void case_void_element()
{
  cxx14::tuple<void> t; // NEG-LINE
  (void)t;
}
