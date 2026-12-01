// D 类不提供：ATOMIC_FLAG_INIT 宏（docs/cxx14差分-04-并发套件.md §6/§8）。
//
// 该宏在 C++20 被废弃/移除；本库的 atomic_flag 默认构造即 clear（文档化语义
// 偏差），因此不再需要也不能使用 ATOMIC_FLAG_INIT。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: ATOMIC_FLAG_INIT
int main()
{
	cxx14::atomic_flag f(ATOMIC_FLAG_INIT); // NEG-LINE: D 类宏不提供
	return f.test_and_set() ? 0 : 1;
}
