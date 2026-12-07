// 负向用例：forward_list 无 push_back/pop_back（单向链表只在头部操作的
// C++14 契约；与参考实现一致，证明本库未额外扩展）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::forward_list<int> fl;
  fl.push_back(1); // NEG-LINE: 标准 forward_list 无 push_back
  return 0;
}

// NEG-EXPECT: has no member named .push_back.|no member named .push_back.|no matching function
