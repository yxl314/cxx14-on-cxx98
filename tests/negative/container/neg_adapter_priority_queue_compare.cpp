// C++14 不为 priority_queue 提供比较运算符（不得提供 C++14 没有的接口）。
// NEG-EXPECT: operator==|no match for|invalid operands to binary expression
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::priority_queue<int> a, b;
  return (a == b) ? 1 : 0; // NEG-LINE
}
