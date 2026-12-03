// 负向测试（VARIADIC-001 固化）：variadic.hpp 旧注释曾承诺"含裸逗号的类型
// 整体加一层括号后手动展开"可用；实际语言层不允许括号包裹模板实参类型
// （`typelist<(T), null_type>` 的 T 不是合法 type-id），必须用 typedef 中转。
#include <cxx14/variadic/variadic.hpp>

int main()
{
  // NEG-EXPECT: (template argument|invalid|expected|not a type|no type)
  // NEG-LINE: 括号 workaround 不成立（VARIADIC-001），必须 typedef 中转
  typedef CXX14_TYPELIST((cxx14::typelist<int, cxx14::null_type>)) via_parens;
  return static_cast<int>(cxx14::tuple_size<via_parens>::value);
}
