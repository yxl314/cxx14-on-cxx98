/* A 类约束：condition_variable 不可拷贝（标准 = delete）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::condition_variable a;
  cxx14::condition_variable b(a); // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
