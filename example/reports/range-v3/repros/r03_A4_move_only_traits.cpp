// A4（库缺陷，仍开放）：is_nothrow_move_constructible / is_move_constructible
// 是「移动即拷贝」的 C++98 近似 → move-only 类型（unique_ptr）判 false。
#include <cxx14/cxx14.hpp>
#include <memory>
#include <type_traits>
#include <cstdio>
int main() {
  int sn = std::is_nothrow_move_constructible<std::unique_ptr<int> >::value ? 1 : 0;
  int cn = cxx14::is_nothrow_move_constructible<std::unique_ptr<int> >::value ? 1 : 0;
  int sm = std::is_move_constructible<std::unique_ptr<int> >::value ? 1 : 0;
  int cm = cxx14::is_move_constructible<std::unique_ptr<int> >::value ? 1 : 0;
  std::printf("std nothrow=%d cxx14 nothrow=%d; std move=%d cxx14 move=%d %s\n",
              sn, cn, sm, cm, (sn == 1 && cn == 0 && sm == 1 && cm == 0) ? "REPRODUCED" : "NOT-REPRODUCED");
  return (sn == 1 && cn == 0) ? 0 : 1;
}
