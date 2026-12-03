// ===========================================================================
// neg_store_order_parameter_not_provided.cpp —— 原子操作不接受 order 形参
//
// C 类：单序政策下成员 store/load/exchange 等固定 seq_cst，不带 order 形参；
// 传第二实参必须编译失败（防止用户误以为可用 relaxed/acquire/release）。
// ===========================================================================
// NEG-EXPECT: no matching function|no matching constructor|no viable|cannot convert|too many arguments to function call

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a(0);
	a.store(1, 0); // NEG-LINE: store 只有单实参形态（无 order）
	return 0;
}
