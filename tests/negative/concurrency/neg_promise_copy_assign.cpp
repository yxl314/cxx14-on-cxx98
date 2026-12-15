/* A 类约束：promise 不可拷贝赋值（标准 = delete；C++98 私有未定义封印）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::promise<int> p;
  cxx14::promise<int> q;
  p = q; // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
