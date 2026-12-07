/* A 类约束：thread 的 INVOKE 参数不匹配仍必须拒绝（PMF 需要对象实参）。
 * 修复 PMF 支持后，此形态必须编译失败（不得被“万能可调用”入口吞掉）。 */
#include <cxx14/concurrency/concurrency.hpp>

struct C { void add(int) { } };

int main()
{
  C c;
  cxx14::thread t(&C::add, &c); // NEG-LINE: 缺 int 实参
  t.join();
  return 0;
}
// NEG-EXPECT: no match|no matching function|cannot be used as a function|invalid conversion|too few arguments|wrong number of arguments
