/* A 类约束：packaged_task 不可拷贝（标准 = delete）。 */
#include <cxx14/concurrency/concurrency.hpp>

int f() { return 0; }

int main()
{
  cxx14::packaged_task<int()> a(&f);
  cxx14::packaged_task<int()> b(a); // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
