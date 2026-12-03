// A 类约束（[tuple.tuple] 引用元素）：tuple<int&> 不能从右值绑定
// （非 const 左值引用不能绑定临时量）。
// NEG-EXPECT: cannot bind non-const lvalue reference|no matching function|no matching constructor
#include <cxx14/tuple/tuple.hpp>

void case_ref_from_rvalue()
{
  cxx14::tuple<int &> t(1); // NEG-LINE
  (void)t;
}
