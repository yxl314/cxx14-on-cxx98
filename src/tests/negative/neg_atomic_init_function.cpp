// D 类不提供：atomic_init（docs/cxx14差分-04-并发套件.md §6/§8）。
//
// atomic_init 在 C++20 被废弃/移除，本库按「不实现 C++14 及之后被废弃/移除的
// 接口」原则不提供；默认构造已给出确定值，无需初始化函数。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: atomic_init
int main()
{
	cxx14::atomic<int> a(1);
	cxx14::atomic_init(&a, 2); // NEG-LINE: D 类 atomic_init 不提供
	return 0;
}
