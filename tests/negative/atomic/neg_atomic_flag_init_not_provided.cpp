// ===========================================================================
// neg_atomic_flag_init_not_provided.cpp —— ATOMIC_FLAG_INIT 不提供
//
// D 类：C++20 移除该宏；本库 atomic_flag 默认构造即 clear（文档化差异），
// 不提供 ATOMIC_FLAG_INIT。
// ===========================================================================
// NEG-EXPECT: not declared|no member named|undeclared identifier|ATOMIC_FLAG_INIT

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic_flag f = ATOMIC_FLAG_INIT; // NEG-LINE: 宏不存在（D 类）
	(void)f;
	return 0;
}
