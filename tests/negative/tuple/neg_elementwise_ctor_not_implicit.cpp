// A 类约束（[tuple.tuple] 20.4.2.1）：元数不匹配的隐式构造必须被拒绝
// （1 个 int 不能隐式构造 2 元 tuple）。
// NEG-EXPECT: cannot convert|conversion from|no matching function|no viable|no matching constructor
#include <cxx14/tuple/tuple.hpp>

void case_implicit()
{
  cxx14::tuple<int, int> t = 1; // NEG-LINE
  (void)t;
}
