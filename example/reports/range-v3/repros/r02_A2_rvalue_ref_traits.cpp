// A2（库缺陷，仍开放）：T&& 形态 trait 覆盖缺失（remove_reference/decay/
// is_reference/is_function/add_* 对右值引用实参给出与 std 不同的结果）。
// 实测期望输出 4 行全 true → REPRODUCED
#include <cxx14/cxx14.hpp>
#include <type_traits>
#include <cstdio>
int main() {
  int a = std::is_same<cxx14::remove_reference<int&&>::type, int&&>::value;      // std: int
  int b = !cxx14::is_reference<int&&>::value;                                    // std: true
  int c = std::is_same<cxx14::decay<int&&>::type, int&&>::value;                 // std: int
  int d = std::is_same<cxx14::add_rvalue_reference<int>::type, int&>::value;     // std: int&&
  std::printf("remove_reference<int&&>!=int:%d is_reference<int&&>==false:%d decay<int&&>!=int:%d add_rvalue_ref<int>==int&:%d %s\n",
              a, b, c, d, (a && b && c && d) ? "REPRODUCED" : "NOT-REPRODUCED");
  return (a && b && c && d) ? 0 : 1;
}
