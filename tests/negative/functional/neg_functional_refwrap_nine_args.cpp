// 负向测试（B 类边界：C++98 定长分派，reference_wrapper::operator() 只有
// 0~8 元定长重载；9 元调用没有候选 —— 诚实不可用，不是静默截断）。
#include <cxx14/functional/functional.hpp>

struct NegNineCallable
{
  typedef int result_type;
  int operator()(int, int, int, int, int, int, int, int, int) const
  { return 0; }
};

int main()
{
  NegNineCallable __c;
  cxx14::reference_wrapper<NegNineCallable> __w(__c);
  int __a = 1;
  // NEG-EXPECT: (no match for call|no matching function|candidate)
  // NEG-LINE: 9 元调用实参超出 reference_wrapper::operator() 的定长重载上限
  return __w(__a, __a, __a, __a, __a, __a, __a, __a, __a);
}
