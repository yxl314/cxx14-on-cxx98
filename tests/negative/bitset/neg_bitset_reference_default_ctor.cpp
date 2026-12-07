// 负向测试（A 类约束：bitset<N>::reference 只能由 bitset::operator[] 产生，
// 默认构造被删除/私有；用户不能自行默认构造代理对象）。
#include <cxx14/bitset/bitset.hpp>

int main()
{
  // NEG-EXPECT: (is private|private within|no matching|no default|deleted|not declared|protect)|calling a private constructor
  // NEG-LINE: reference 无公开默认构造
  cxx14::bitset<8>::reference __r;
  __r = true;
  return 0;
}
