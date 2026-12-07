// A 类约束（[tuple.rel] / A-TUPLE-W2-001）：比较两个 tuple 要求元素个数相同
// （libstdc++ 用 static_assert("tuple objects can only be compared if they have
// equal sizes") 拒绝；修复前 cxx14 的 ==/!=/</>= 会按左元数前缀比较、>/<= 硬错）。
// Apple clang 诊断措辞为 "invalid operands to binary expression"（语义同：
// 不等元数 tuple 无匹配比较运算符，属同一语言语义）。
// NEG-EXPECT: no match|no matching function|static assertion|ambiguous|not a function template|invalid operands
#include <cxx14/tuple/tuple.hpp>

void case_compare_arity_mismatch()
{
  cxx14::tuple<int, char, int> a(1, 'x', 2);
  cxx14::tuple<int, char, int, int> b(1, 'x', 2, 9);
  (void)(a == b); // NEG-LINE
  (void)(a != b);
  (void)(a < b);
  (void)(a > b);
  (void)(a <= b);
  (void)(a >= b);
}
