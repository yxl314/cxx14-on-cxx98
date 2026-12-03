// B 类边界（C++98 无右值引用）：tuple_cat 只接受 const tuple<...>&，
// 右值源（std C++14 合法）在本库必须硬错（tag 载体未提供 tuple_cat 重载）。
// NEG-EXPECT: no matching function|cannot bind non-const lvalue reference
#include <cxx14/tuple/tuple.hpp>

void case_cat_rvalue()
{
  cxx14::tuple<int> t(1);
  (void)cxx14::tuple_cat(cxx14::move(t)); // NEG-LINE
}
