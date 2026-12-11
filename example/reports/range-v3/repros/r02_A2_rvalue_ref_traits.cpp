// A1/A2（原库缺陷）：T&& 形态 trait 覆盖缺失（remove_reference/decay/
// is_reference/is_function/add_* 对右值引用实参曾与 std 不同）。
// R4 类型萃取内建化后：C++11/14 标准模式按 T&& 偏特化精确。
// 实测（g++ 15.2 / clang++ 22.1，-std=c++14）：4 项全 0 → NOT-REPRODUCED（已修复）。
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
