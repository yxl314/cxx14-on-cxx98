// B 类边界：C++14 [tuple.cnstr]/8 的转换构造以 is_constructible 为准——元素仅可
// **显式**转换（如 explicit E(int)）时 std 合法；本库 C++98 无条件 explicit，
// 逐元素初始化要求隐式转换 → 该形态硬错（已知差异，需 C++98 不可表达的语义）。
// NEG-EXPECT: no matching function|no known conversion|not a function|no matching constructor
#include <cxx14/tuple/tuple.hpp>

struct ExplicitOnly
{
  int v;
  explicit ExplicitOnly(int __x) : v(__x) {}
};

void case_tuple_explicit_element_ctor()
{
  cxx14::tuple<ExplicitOnly> t(cxx14::make_tuple(1));  // NEG-LINE
  (void)t;
}
