// B 类边界（docs/test-contract/concurrency.md #10）：call_once 的「调用并丢弃结果」
// 分派为 0~8 元定长重载；fn + 9 个实参必须被拒绝。
#include <cxx14/concurrency/concurrency.hpp>

void nine_args(int, int, int, int, int, int, int, int, int) { }

// NEG-EXPECT: no matching function|no viable|candidate
int main()
{
  cxx14::once_flag flag;
  cxx14::call_once(flag, nine_args, 0, 1, 2, 3, 4, 5, 6, 7, 8); // NEG-LINE
  return 0;
}
