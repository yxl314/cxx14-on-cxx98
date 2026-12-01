// C 类不提供：`*_at_thread_exit` 系列
// （docs/cxx14差分-04-并发套件.md §5、docs/cxx14模拟-04-并发套件.md §3：
//  C++98 无线程退出钩子，退化为「立即就绪」即语义谎言，故整体不提供）。
//
// 覆盖 promise::set_value_at_thread_exit。另两个同族接口
// （set_exception_at_thread_exit / packaged_task::make_ready_at_thread_exit）
// 已在各自负向用例中体现；本用例固定「promise 上不存在该成员」。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-EXPECT: set_value_at_thread_exit
int main()
{
	cxx14::promise<int> p;
	p.set_value_at_thread_exit(42); // NEG-LINE: C 类 at_thread_exit 接口不提供
	return 0;
}
