// ===========================================================================
// neg_memory_order_not_provided.cpp —— memory_order 枚举/弱序族不提供
//
// C 类：本库单一 seq_cst 强序模型（CXX14_ATOMIC_SEQ_CST_ONLY=1），不提供
// [atomics.order] 的 memory_order 枚举与 memory_order_* 常量；需要弱序的
// 代码必须显式改用其它同步设施（文档化 C 类边界）。
// ===========================================================================
// NEG-EXPECT: not declared|is not a member|no member named|undeclared identifier

#include <cxx14/atomic/atomic.hpp>

int main()
{
	const int order = static_cast<int>(cxx14::memory_order_seq_cst); // NEG-LINE
	(void)order;
	return 0;
}
