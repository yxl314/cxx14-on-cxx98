// 负向测试（A 类约束违反：invoke 的成员函数分派要求实参数匹配成员函数签名；
// 少给形参必须编译失败，而不是在运行期静默截断）。
#include <cxx14/functional/functional.hpp>

struct NegWidget
{
  int add(int __a, int __b) const { return __a + __b; }
};

int main()
{
  NegWidget __w;
  // NEG-EXPECT: (too few arguments|no matching function|no match)
  // NEG-LINE: add 需要 2 个实参，这里只给对象没有实参
  int __r = cxx14::invoke(&NegWidget::add, __w);
  return __r;
}
