/* A 类约束：once_flag 不可拷贝（std = deleted）；拷贝构造在 private 区声明，
 * 必须编译期被拒绝（不是链接期）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::once_flag a;
  cxx14::once_flag b(a); // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
