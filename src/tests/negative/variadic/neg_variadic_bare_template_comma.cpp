// 负向测试（预处理固有限制，见 variadic.hpp §6 已知局限 9）：CXX14_TYPELIST
// 的实参含裸模板逗号时计数必然错（预处理器无法区分实参分隔逗号与模板逗号），
// 必须先用 typedef 起别名。本用例固化"裸逗号必须失败"。
#include <cxx14/variadic/variadic.hpp>

int main()
{
  // NEG-EXPECT: (CXX14_TYPELIST_ARITY|template argument|invalid|expected|not declared)
  // NEG-LINE: 裸模板逗号必须 typedef 中转，直接传必须编译失败
  typedef CXX14_TYPELIST(cxx14::typelist<int, cxx14::null_type>) via_bare;
  return static_cast<int>(cxx14::tuple_size<via_bare>::value);
}
