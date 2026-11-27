// C++14 [atomics.types.generic]：atomic<bool> 是独立特化，
// 没有 fetch_* 与 ++/--（GCC 6.4 原文 "NB: No operators or fetch-operations"）。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: no matching (member )?function
int main()
{
	cxx14::atomic<bool> a(false);
	a.fetch_add(true); // NEG-LINE: atomic<bool> 没有 fetch_add
	return 0;
}
