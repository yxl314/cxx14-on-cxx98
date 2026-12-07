// 负向用例：forward_list 无 rbegin()/rend()（单向链表标准无反向迭代器；
// 与参考实现一致）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::forward_list<int> fl;
  fl.push_front(1);
  (void)fl.rbegin(); // NEG-LINE: forward_list 标准无 rbegin
  return 0;
}

// NEG-EXPECT: has no member named .rbegin.|no member named .rbegin.|no matching function
