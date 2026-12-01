// C 类不提供：kill_dependency（docs/cxx14差分-04-并发套件.md §6、
// docs/cxx14模拟-04-并发套件.md §3）。
//
// kill_dependency 只配合 memory_order_consume 有意义；本库不提供 consume 与任何
// 弱序接口，故该函数也不提供（不是「省略实现」，而是不存在该名字）。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: kill_dependency
int main()
{
	(void)cxx14::kill_dependency(7); // NEG-LINE: C 类 kill_dependency 不提供
	return 0;
}
