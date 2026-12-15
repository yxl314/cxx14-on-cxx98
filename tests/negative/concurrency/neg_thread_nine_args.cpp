// B 类边界（docs/test-contract/concurrency.md #8）：thread 的「可调用体 + 实参」构造
// 为 0~8 元定长重载；fn + 9 个实参必须被拒绝。
#include <cxx14/concurrency/concurrency.hpp>

void nine_args(int, int, int, int, int, int, int, int, int) { }

// NEG-EXPECT: no matching function|no viable|candidate
int main()
{
  cxx14::thread t(nine_args, 0, 1, 2, 3, 4, 5, 6, 7, 8); // NEG-LINE
  return 0;
}
