// 负向测试（宏契约）：不提供 CXX14_TYPELIST_0 / CXX14_TYPELIST()；空类型表
// 必须直接写 cxx14::null_type。C++98 无法把"零实参"与"一个空实参"区分，
// 空调用在语言层必然失败（诚实不可用）。
#include <cxx14/variadic/variadic.hpp>

int main()
{
  // NEG-EXPECT: (CXX14_TYPELIST_ARITY|template argument|invalid|expected|not declared|primary-expression)
  // NEG-LINE: CXX14_TYPELIST() 空调用必须编译失败（空表写 null_type）
  typedef CXX14_TYPELIST() empty_list;
  return static_cast<int>(cxx14::tuple_size<empty_list>::value);
}
