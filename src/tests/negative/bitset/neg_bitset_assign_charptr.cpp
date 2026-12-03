// 负向测试（A 类约束：bitset 没有 operator=(const CharT*)；
// const char* 构造是 explicit，因此赋值也不可行）。
#include <cxx14/bitset/bitset.hpp>

int main()
{
  cxx14::bitset<8> __b;
  // NEG-EXPECT: (no match|no matching|no operator|could not convert|invalid conversion|ambiguous)|no viable overloaded
  // NEG-LINE: 不能用字符串字面量给 bitset 赋值
  __b = "10101010";
  return 0;
}
