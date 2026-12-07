// ===========================================================================
// neg_generic_long_double_not_provided.cpp —— atomic<long double> 必须拒绝
//
// [atomics.types.generic] 的通用特化未提供（C 类：C++98 无 trivially-copyable
// 判定）；且长双精度原子在各平台无统一无锁保证。
// ===========================================================================
// NEG-EXPECT: incomplete type|undefined template|invalid use of incomplete

#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<long double> a; // NEG-LINE: long double 泛型特化未提供
	(void)a;
	return 0;
}
