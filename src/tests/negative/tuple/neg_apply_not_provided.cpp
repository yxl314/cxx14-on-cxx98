// D 类（[tuple.apply] 20.4.2.9 是 C++17 接口；docs/cxx14差分-02-STL.md
// 明确“apply 是 C++17 且 GCC 6.4 无，不提供”）。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching
#include <cxx14/tuple/tuple.hpp>

void tuple_apply_case()
{
  cxx14::tuple<int> t(1);
  (void)cxx14::apply(&tuple_apply_case, t); // NEG-LINE
}
