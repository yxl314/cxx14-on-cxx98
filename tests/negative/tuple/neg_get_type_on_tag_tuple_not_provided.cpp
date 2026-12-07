// B 类边界：get<T>(tag<tuple>) 未提供（文档化：用 get<I> + move 表达）
// —— C++14 std 的 get<T>(tuple&&) 形态在本库不存在。
// NEG-EXPECT: no matching function|no type named
#include <cxx14/tuple/tuple.hpp>

void case_get_type_tag()
{
  cxx14::tuple<int> t(1);
  (void)cxx14::get<int>(cxx14::move(t)); // NEG-LINE
}
