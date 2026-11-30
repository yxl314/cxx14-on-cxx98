// C++14 [atomics.types.operations.req]：fetch_add/sub 只属于整型特化；
// 浮点（主模板，锁路）调用 fetch_add 必须失败（GCC 6.4 中根本没有该成员）。
// task-40：按 GCC 源重做后该成员不存在，GCC 4.4.7 的诊断措辞是 "has no member
// named"，故 NEG-EXPECT 同时接受两种措辞。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: no matching (member )?function|has no member named
int main()
{
	cxx14::atomic<double> a(1.5);
	a.fetch_add(0.5); // NEG-LINE: 浮点原子没有 fetch_add
	return 0;
}
