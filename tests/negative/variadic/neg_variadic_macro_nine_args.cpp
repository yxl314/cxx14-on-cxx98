// 负向测试（B 类边界：公开变参入口 CXX14_TYPELIST(...) 只支持 1~8 元；
// 9 元命中显式错误宏，诊断固定含 CXX14_TYPELIST_ARITY，不静默接受）。
#include <cxx14/variadic/variadic.hpp>

int main()
{
  // NEG-EXPECT: CXX14_TYPELIST_ARITY
  // NEG-LINE: CXX14_TYPELIST 超过 8 元必须报显式元数错误
  typedef CXX14_TYPELIST(int, int, int, int, int, int, int, int, int) nine;
  return static_cast<int>(cxx14::tuple_size<nine>::value);
}
