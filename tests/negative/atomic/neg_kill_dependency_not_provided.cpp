// ===========================================================================
// neg_kill_dependency_not_provided.cpp —— kill_dependency 不提供
//
// C 类：kill_dependency 只配合 memory_order_consume 有意义，本库无弱序模型，
// 故 [atomics.order] 的 kill_dependency 不提供。
// ===========================================================================
// NEG-EXPECT: not declared|not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	int x = 0;
	const int v = cxx14::kill_dependency(x); // NEG-LINE
	(void)v;
	return 0;
}
