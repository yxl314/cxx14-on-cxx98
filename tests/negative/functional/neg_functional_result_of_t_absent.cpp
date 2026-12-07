// 负向测试（C 类语言硬限制：C++98 没有 alias template，故不提供 C++14 的
// `result_of_t` 别名；等价写法是 `typename cxx14::result_of<...>::type`）。
// v8.1 起 `cxx14::result_of` 本身是公开 API（未来改进清单 #2），此负向用例从
// 「公开名不存在」改为「`_t` 别名不存在」（C 类仍成立，见契约 functional.md #53）。
#include <cxx14/functional/functional.hpp>

struct NegResultFunctor
{
  typedef int result_type;
  int operator()() const { return 0; }
};

int main()
{
  // NEG-EXPECT: result_of_t.*(not a member|no member|not declared)|no template named
  // C++98 无 alias template：result_of_t 别名不存在（C 类边界）
  typedef cxx14::result_of_t<NegResultFunctor()> __res; // NEG-LINE
  __res::type *__p = 0;
  (void)__p;
  return 0;
}
