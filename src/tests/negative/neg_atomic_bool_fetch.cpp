// C++14 [atomics.types.generic]：atomic<bool> 是独立特化，
// 没有 fetch_* 与 ++/--（GCC 6.4 原文 "NB: No operators or fetch-operations"）。
// task-40：按 GCC 源重做后该成员"根本不存在"（旧自研版是 SFINAE 掉的成员模板，
// 报错措辞为 no matching function），故 NEG-EXPECT 同时接受两种诊断措辞。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: no matching (member )?function|has no member named
int main()
{
	cxx14::atomic<bool> a(false);
	a.fetch_add(true); // NEG-LINE: atomic<bool> 没有 fetch_add
	return 0;
}
