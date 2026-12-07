// 负向用例：list 无 operator[]（C++14 [list] 未提供；随机访问不是链表契约）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::list<int> l;
  l.push_back(1);
  (void)l[0]; // NEG-LINE: list 标准无 operator[]
  return 0;
}

// NEG-EXPECT: no match for .operator\[\]|has no member named .operator|invalid types|no matching function|does not provide a subscript operator
