// D 类：C++17 std::uninitialized_move 不提供（C++14 只有 copy/copy_n/fill/fill_n）。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching
#include <cxx14/memory/memory.hpp>

void case_uninitialized_move()
{
  int src[1];
  src[0] = 7;
  int dst[1];
  cxx14::uninitialized_move(src, src + 1, dst); // NEG-LINE
}
