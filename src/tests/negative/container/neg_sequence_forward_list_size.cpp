// 负向用例：forward_list 无 size()（C++14 [forwardlist] 本就未提供 size，
// 与参考实现一致；证明本库没有额外"便利"成员）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::forward_list<int> fl;
  fl.push_front(1);
  (void)fl.size(); // NEG-LINE: forward_list 标准无 size()
  return 0;
}

// NEG-EXPECT: has no member named .size.|no member named .size.|no matching function
