// 负向测试（C 类：本库不把 result_of 提升为公开的 cxx14::result_of；
// 只有 functional_contract::result_of 内部契约）。
#include <cxx14/functional/functional.hpp>

struct NegResultFunctor
{
  typedef int result_type;
  int operator()() const { return 0; }
};

int main()
{
  // NEG-EXPECT: result_of.*(not a member|no member|not declared)|no template named
  // NEG-LINE: cxx14::result_of 公开名不存在
  typedef cxx14::result_of<NegResultFunctor()> __res;
  __res::type *__p = 0;
  (void)__p;
  return 0;
}
