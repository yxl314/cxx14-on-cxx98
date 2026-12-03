// 负向测试（A 类约束违反：bind 至少需要 1 个实参（被绑定的可调用体））。
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (no matching function|no match for|candidate)
  // NEG-LINE: bind() 无零实参重载
  cxx14::bind();
  return 0;
}
