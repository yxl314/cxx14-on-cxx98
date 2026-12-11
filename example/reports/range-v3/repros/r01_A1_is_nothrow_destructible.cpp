// A1/A3（原库缺陷）：cxx14::is_nothrow_destructible 对「非平凡但 noexcept」的
// 析构曾返回 false（C++98 近似）。
// R4 类型萃取内建化（main 9b062289 / e8f13a01）后：C++11/14 标准模式用
// decltype/noexcept(declval<T&>().~T()) 表达式探针精确 → 与 std 一致。
// 实测（g++ 15.2 / clang++ 22.1，-std=c++14）：std=1 cxx14=1 → NOT-REPRODUCED（已修复）。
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
