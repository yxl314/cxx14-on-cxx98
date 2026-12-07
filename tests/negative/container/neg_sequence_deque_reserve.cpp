// 负向用例：deque 无 reserve()（C++14 [deque] 未提供；与参考实现一致）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::deque<int> d;
  d.reserve(10); // NEG-LINE: deque 标准无 reserve()
  return 0;
}

// NEG-EXPECT: has no member named .reserve.|no member named .reserve.|no matching function
