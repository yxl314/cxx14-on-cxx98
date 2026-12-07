// 负向测试（B 类边界：弱结果类型只对提供 result_type 的函数对象成立；
// 无 result_type 的可调用体没有 result_of::type，必须编译失败）。
#include <cxx14/functional/functional.hpp>

struct NegNoResult
{
  int operator()(int __x) const { return __x; }
};

int main()
{
  typedef cxx14::functional_contract::result_of<NegNoResult(int)> __res;
  // NEG-EXPECT: (no type named|'type' in|is not a member|no member)
  // NEG-LINE: 无 result_type 的可调用体没有 result_of::type
  typename __res::type __v = 0;
  return (int)__v;
}
