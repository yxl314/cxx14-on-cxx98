/* A 类约束：mutex 不可拷贝（标准 = delete）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::mutex a;
  cxx14::mutex b(a); // NEG-LINE
  b.unlock();
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
