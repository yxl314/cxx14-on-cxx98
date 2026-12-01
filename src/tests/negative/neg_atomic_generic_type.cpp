// C 类不提供：泛型 atomic<T>（docs/cxx14差分-04-并发套件.md §6、
// docs/cxx14模拟-04-并发套件.md §3）。
//
// C++98 无法判定 trivially-copyable，对任意 T 泛化（锁 + memcpy/memcmp）会破坏
// 原子性保证，故本库只声明 atomic 主模板、**不给定义**：可用的只有 bool、
// 整型特化与 atomic<T*>。对未特化类型实例化必须编译失败（incomplete type）。
#include <cxx14/atomic/atomic.hpp>

struct Pod
{
	int a;
	int b;
};

// NEG-EXPECT: incomplete type|undefined template|implicit instantiation
int main()
{
	cxx14::atomic<Pod> a; // NEG-LINE: 泛型 atomic<POD> 属 C 类，必须不可用
	return 0;
}
