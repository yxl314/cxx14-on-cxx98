// A 类约束（[tuple.rel]）：比较两个 tuple 要求元素个数相同
// （libstdc++ 用 static_assert 拒绝；Apple clang 报 invalid operands，语义同）。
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
