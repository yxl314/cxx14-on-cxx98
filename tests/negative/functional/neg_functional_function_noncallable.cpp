// 负向测试（A 类约束违反：function 的模板构造只接受可调用体；
// 与签名不匹配的调用必须编译失败）。
#include <cxx14/functional/functional.hpp>

struct NegVoid0
{
  void operator()() const {}
};

int main()
{
  // NEG-EXPECT: (no match|no matching function|invalid|no viable|too many arguments)
  // NEG-LINE: 0 元无参可调用体不能被 function<int(int)> 接受
  cxx14::function<int(int)> __f((NegVoid0()));
  return __f ? 1 : 0;
}
