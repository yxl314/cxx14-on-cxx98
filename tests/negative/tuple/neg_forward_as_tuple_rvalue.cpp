// B 类边界（C++98 无右值引用）：forward_as_tuple 的形参是 T&，
// 右值实参（std C++14 合法：tuple<int&&>）在本库必须硬错。
// NEG-EXPECT: cannot bind non-const lvalue reference|no matching function
#include <cxx14/tuple/tuple.hpp>

void case_fwd_rvalue()
{
  (void)cxx14::forward_as_tuple(1); // NEG-LINE
}
