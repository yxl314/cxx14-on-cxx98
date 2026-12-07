// 负向用例：cbegin() 返回 const_iterator，不能赋给可变 iterator
// （[container.requirements] 的 const 正确性；禁止 const_iterator → iterator 隐式转换）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(3, 1);
  cxx14::vector<int>::iterator it = v.cbegin(); // NEG-LINE: 单向转换，反向必须拒绝
  (void)it;
  return 0;
}

// NEG-EXPECT: cannot convert|no viable conversion|no matching (function|constructor)|conversion from|cannot initialize a member subobject
