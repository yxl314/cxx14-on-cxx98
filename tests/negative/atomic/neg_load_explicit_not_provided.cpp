// ===========================================================================
// neg_load_explicit_not_provided.cpp —— 全部 *_explicit 家族不提供
//
// C 类：单序政策下没有 order 形参，原子 load/store/exchange/fetch 的
// *_explicit 变体（[atomics.types.operations]）整体不提供。
// ===========================================================================
// NEG-EXPECT: not declared|no matching function|not a member|undeclared identifier|no member named

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a(0);
	const int v = cxx14::atomic_load_explicit(&a, 5); // NEG-LINE
	(void)v;
	return 0;
}
