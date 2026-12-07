/* A 类约束：thread 不可拷贝赋值。 */
#include <cxx14/concurrency/concurrency.hpp>

void noop() { }

int main()
{
  cxx14::thread a(noop);
  cxx14::thread b;
  b = a; // NEG-LINE
  b.join();
  a.join();
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
