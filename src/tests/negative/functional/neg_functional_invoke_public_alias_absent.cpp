// 负向测试（C 类：GCC 6.4 的 __invoke 是内部名；公开面只提供 cxx14::invoke，
// 不暴露 cxx14::__invoke 别名）。
#include <cxx14/functional/functional.hpp>

struct NegInvokeFunctor
{
  int operator()(int __x) const { return __x; }
};

int main()
{
  NegInvokeFunctor __f;
  int __a = 1;
  // NEG-EXPECT: __invoke.*(not a member|no member|not declared)|no member named
  // NEG-LINE: cxx14::__invoke 公开别名不存在（内部实现在 detail::functional）
  int __r = cxx14::__invoke(__f, __a);
  return __r;
}
