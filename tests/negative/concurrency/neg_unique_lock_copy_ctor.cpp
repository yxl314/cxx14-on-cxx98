/* A 类约束：unique_lock 不可拷贝（标准 = delete）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> a(m);
  cxx14::unique_lock<cxx14::mutex> b(a); // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
