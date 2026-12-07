/* A 类约束：shared_timed_mutex 不可拷贝（标准 = delete）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::shared_timed_mutex a;
  cxx14::shared_timed_mutex b(a); // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
