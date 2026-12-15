/* A 类约束：packaged_task 不可拷贝赋值（标准 = delete；C++98 私有未定义封印）。 */
#include <cxx14/concurrency/concurrency.hpp>

int f() { return 0; }

int main()
{
  cxx14::packaged_task<int()> a(&f);
  cxx14::packaged_task<int()> b;
  a = b; // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
