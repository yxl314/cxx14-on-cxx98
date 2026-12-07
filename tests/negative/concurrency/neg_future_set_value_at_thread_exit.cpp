/* C 类：promise::set_value_at_thread_exit 不提供（C++98 无线程退出钩子，
 * 退化为“立即就绪”即语义谎言；docs/cxx14差分-04 §5）。 */
#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::promise<int> p;
  cxx14::future<int> f = p.get_future();
  p.set_value_at_thread_exit(1); // NEG-LINE
  return f.get() == 1 ? 0 : 1;
}
// NEG-EXPECT: no member|not a member|has no member|no matching function
