/* C 类：packaged_task::make_ready_at_thread_exit 不提供。 */
#include <cxx14/concurrency/concurrency.hpp>

int f() { return 1; }

int main()
{
  cxx14::packaged_task<int()> t(&f);
  t.make_ready_at_thread_exit(); // NEG-LINE
  return 0;
}
// NEG-EXPECT: no member|not a member|has no member|no matching function
