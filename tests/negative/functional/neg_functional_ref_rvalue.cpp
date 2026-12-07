// 负向测试（A 类约束违反：reference_wrapper 只能绑定左值）。
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (no matching function|no match for|invalid initialization|cannot bind)
  // NEG-LINE: ref(42) 不能绑定临时量（reference_wrapper 引用语义要求左值）
  cxx14::reference_wrapper<int> __r = cxx14::ref(42);
  return __r.get();
}
