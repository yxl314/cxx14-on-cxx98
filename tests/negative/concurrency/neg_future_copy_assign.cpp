/* A 类约束（1.0.8 B 收口升级）：future 不可拷贝赋值
 * （C++14 标准 = delete；C++98 private 未定义声明封印，同为编译期拒绝）。
 * 转移语义请用 tag 赋值：f = cxx14::move(g)。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::future<int> f;
  cxx14::future<int> g;
  f = g; // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
