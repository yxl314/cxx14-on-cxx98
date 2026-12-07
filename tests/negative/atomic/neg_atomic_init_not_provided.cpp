// ===========================================================================
// neg_atomic_init_not_provided.cpp —— atomic_init 不提供
//
// D 类：C++20 移除 atomic_init/ATOMIC_VAR_INIT；本库默认构造给出确定值，
// 初始化直接走构造函数。
// ===========================================================================
// NEG-EXPECT: not declared|not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a;
	cxx14::atomic_init(&a, 1); // NEG-LINE: C++20 已移除（D 类不提供）
	return 0;
}
