// b0_probe.cpp —— gcc4.4.7 -Wtype-limits 定向探针：bitset<0> 全 API 实例化
//   g++-4.4 -std=c++98 -Wall -Wextra -pedantic -Werror -I include b0_probe.cpp
// 历史：bitset.hpp:1033/1046（operator<</>>= 越界比较）与 1513（流提取循环）
// 在 _Nb==0 实例化时触发 GCC 4.4 -Wtype-limits；本探针逐一实例化这些路径。
#include <cxx14/bitset/bitset.hpp>

#include <sstream>
#include <string>

int main()
{
  typedef cxx14::bitset<0> B0;

  // 默认构造 / 字符串构造 / 拷贝
  B0 a;
  B0 b(std::string(""));
  B0 c(a);

  // 移位（operators <<= / >>=：_Nb==0 越界比较路径）
  a <<= 1;
  a >>= 1;
  a <<= 0;
  a >>= 0;
  a <<= 64;
  a >>= 64;

  // 自由移位（operator<< / >>）
  B0 d = a << 1;
  B0 e = a >> 1;

  // 位运算 / 比较
  a &= b;
  a |= b;
  a ^= b;
  d = ~a;
  (void)(a == b);
  (void)(a != b);

  // 成员
  a.set();
  a.reset();
  a.flip();
  // N=0：任何位置都越界（set/reset/flip 抛 out_of_range，test/[0] 属前置条件
  // 违反）——只为实例化 -Wtype-limits 相关代码路径，不执行未定义行为。
  try { a.set(0); } catch (...) {}
  try { a.reset(0); } catch (...) {}
  try { a.flip(0); } catch (...) {}
  try { (void)a.test(0); } catch (...) {}
  try { (void)a[0]; } catch (...) {}
  (void)a.count();
  (void)a.any();
  (void)a.none();
  (void)a.all();
  (void)a.size();

  // 转换 / 流
  (void)a.to_string();
  (void)a.to_string('0', '1');
  (void)a.to_ulong();
  (void)a.to_ullong();
  (void)a._Find_first();
  (void)a._Find_next(0);

  std::ostringstream __os;
  __os << a;
  std::istringstream __is("101");
  __is >> a;
  std::wostringstream __wos;
  __wos << a;
  std::wistringstream __wis(L"101");
  __wis >> a;

  (void)d;
  (void)e;
  (void)c;
  return 0;
}
