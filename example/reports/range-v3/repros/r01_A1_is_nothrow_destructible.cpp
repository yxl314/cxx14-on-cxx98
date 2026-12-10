// A1（库缺陷，仍开放）：cxx14::is_nothrow_destructible 对「非平凡但 noexcept」
// 的析构返回 false（GCC 无 __is_nothrow_destructible 内建，库走
// __has_trivial_destructor 近似；库文档已登记 B 类近似）。
// 实测期望输出：std=1 cxx14=0 → REPRODUCED
#include <cxx14/cxx14.hpp>
#include <type_traits>
#include <cstdio>
struct S { ~S() {} };
int main() {
  int s = std::is_nothrow_destructible<S>::value ? 1 : 0;
  int c = cxx14::is_nothrow_destructible<S>::value ? 1 : 0;
  std::printf("std=%d cxx14=%d %s\n", s, c, (s == 1 && c == 0) ? "REPRODUCED" : "NOT-REPRODUCED");
  return (s == 1 && c == 0) ? 0 : 1;
}
