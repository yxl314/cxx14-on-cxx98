// D 类（piecewise pair 构造属 utility 模块边界，本轮不实现：
// docs/cxx14模拟-02-STL.md 记录；piecewise_construct_t 类型本身可见）。
// NEG-EXPECT: no matching function|no viable|no matching constructor
#include <cxx14/tuple/tuple.hpp>

void case_piecewise()
{
  cxx14::tuple<int, int> t(cxx14::piecewise_construct, cxx14::tuple<int>(1),
                           cxx14::tuple<int>(2)); // NEG-LINE
  (void)t;
}
