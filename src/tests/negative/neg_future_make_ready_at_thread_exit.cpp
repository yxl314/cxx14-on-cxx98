// C 类不提供：packaged_task::make_ready_at_thread_exit
// （docs/cxx14差分-04-并发套件.md §5、docs/cxx14模拟-04-并发套件.md §3）。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-EXPECT: make_ready_at_thread_exit
int main()
{
	cxx14::packaged_task<int()> t;
	(void)t;
	t.make_ready_at_thread_exit(); // NEG-LINE: C 类 at_thread_exit 接口不提供
	return 0;
}
