// 负向测试（B 类边界：C++98 定长分派，std::function 只有 0~8 元 9 个偏特化；
// 9 元签名是不完整类型 —— 诚实不可用，不是静默截断）。
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (incomplete type|incomplete|no type named)
  // NEG-LINE: function<int(int*9)> 无 9 元偏特化，实例化即编译失败
  cxx14::function<int(int, int, int, int, int, int, int, int, int)> __f;
  (void)__f;
  return 0;
}
