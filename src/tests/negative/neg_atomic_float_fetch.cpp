// C++14 [atomics.types.operations.req]：fetch_add/sub 只属于整型特化；
// 浮点（主模板，锁路）调用 fetch_add 必须失败（GCC 6.4 中根本没有该成员）。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: no matching (member )?function
int main()
{
	cxx14::atomic<double> a(1.5);
	a.fetch_add(0.5); // NEG-LINE: 浮点原子没有 fetch_add
	return 0;
}
