// D 类不提供：ATOMIC_VAR_INIT 宏（docs/cxx14差分-04-并发套件.md §6/§8）。
//
// 该宏在 C++20 被废弃/移除，本库按 P6 原则不提供；默认/值构造已给出确定值。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: ATOMIC_VAR_INIT
int main()
{
	cxx14::atomic<int> v(ATOMIC_VAR_INIT(42)); // NEG-LINE: D 类宏不提供
	return v.load() == 42 ? 0 : 1;
}
