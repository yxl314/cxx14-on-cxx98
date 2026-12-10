// 负向边界：语言层不允许括号包裹模板实参类型（`typelist<(T), null_type>` 的 T 不是合法
// type-id），含裸逗号的类型必须用 typedef 中转，不能用括号 workaround。
#include <cxx14/variadic/variadic.hpp>

int main()
{
  // NEG-EXPECT: (template argument|invalid|expected|not a type|no type)
  // NEG-LINE: 括号 workaround 不成立（VARIADIC-001），必须 typedef 中转
  typedef CXX14_TYPELIST((cxx14::typelist<int, cxx14::null_type>)) via_parens;
  return static_cast<int>(cxx14::tuple_size<via_parens>::value);
}
