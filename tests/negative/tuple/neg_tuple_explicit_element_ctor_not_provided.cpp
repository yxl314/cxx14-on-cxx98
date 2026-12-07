// B 类边界（task-39 / 狩猎 T-04）：C++14 [tuple.cnstr]/8 的转换构造以
// is_constructible 为准——元素仅可**显式**转换（如 explicit E(int)）时，
// `tuple<E> t(make_tuple(1));` 在 std 用显式转换构造 + 直接初始化合法。
// 本库 C++98 无条件 explicit，转换构造经基类 `_Head_base(const int&)` 逐元素
// 初始化，要求隐式转换 → 该形态硬错（与 std 的已知差异，登记为 B 类边界，
// 修复需 C++98 不可表达的 is_constructible 语义）。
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
