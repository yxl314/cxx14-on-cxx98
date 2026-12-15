/* A 类约束：shared_lock 不可拷贝赋值（标准 = delete；C++98 私有未定义封印）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::shared_timed_mutex m;
  cxx14::shared_lock<cxx14::shared_timed_mutex> a(m);
  cxx14::shared_lock<cxx14::shared_timed_mutex> b(m);
  a = b; // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
