/* A 类约束：promise 不可拷贝（标准 = delete）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::promise<int> p;
  cxx14::promise<int> q(p); // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
