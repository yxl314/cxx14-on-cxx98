/* A 类约束（BUG-TW-CONCURRENCY-001 回归）：once_flag 不可拷贝（std = deleted）。
 * 修复后拷贝构造在 private 区声明，必须**编译期**被拒绝（不是链接期）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::once_flag a;
  cxx14::once_flag b(a); // NEG-LINE
  return 0;
}
// NEG-EXPECT: private|cannot be copied|deleted
