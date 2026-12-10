// 负向测试（A 类约束违反：reference_wrapper 只能以「cv 不增的左值」构造）。
#include <cxx14/functional/functional.hpp>

int main()
{
  const int value = 5;
  // NEG-EXPECT: (no matching function|no match for|invalid initialization|cannot bind|is private|private)
  // NEG-LINE: const 左值不能构造 reference_wrapper<int>（应使用 cref / reference_wrapper<const int>）
  cxx14::reference_wrapper<int> __r(value);
  return __r.get();
}
