// 负向测试（A 类约束：bitset 的 const CharT* 构造是 explicit，禁止隐式转换）。
#include <cxx14/bitset/bitset.hpp>

int main()
{
  // NEG-EXPECT: (no match|no matching|explicit|could not convert|conversion|invalid conversion)
  // NEG-LINE: 隐式从 const char* 初始化 bitset 必须被拒绝（explicit 构造）
  cxx14::bitset<8> __b = "10101010";
  return __b.test(0) ? 0 : 1;
}
