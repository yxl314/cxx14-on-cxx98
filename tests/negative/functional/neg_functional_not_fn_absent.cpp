// 负向测试（D 类：C++14 不提供、C++17 才有的接口 —— 本移植不实现 not_fn）。
#include <cxx14/functional/functional.hpp>

struct NegLess
{
  bool operator()(int __a, int __b) const { return __a < __b; }
};

int main()
{
  NegLess __less;
  // NEG-EXPECT: not_fn.*(not a member|no member|not declared)
  // NEG-LINE: cxx14 不提供 not_fn（[func.not_fn] 是 C++17 设施）
  bool __r = cxx14::not_fn(__less)(1, 2);
  return __r ? 0 : 1;
}
