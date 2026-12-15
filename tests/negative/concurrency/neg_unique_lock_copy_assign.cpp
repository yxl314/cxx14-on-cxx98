/* A 类约束：unique_lock 不可拷贝赋值（标准 = delete；C++98 私有未定义封印）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> a(m);
  cxx14::unique_lock<cxx14::mutex> b(m);
  a = b; // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
