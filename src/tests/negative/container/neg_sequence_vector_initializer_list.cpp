// 负向用例：C 类「initializer_list 构造/插入不提供」。
// C++98 无 initializer_list 语法，本库按兼容文档 §6/§13 不伪造该接口；
// 本用例证明 cxx14:: 公开面**真的没有** initializer_list 名字。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(cxx14::initializer_list<int>()); // NEG-LINE: C 类接口不存在
  (void)v;
  return 0;
}

// NEG-EXPECT: is not a member|no type named|does not name a type|has not been declared|no member named
