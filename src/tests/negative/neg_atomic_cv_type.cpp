// C++14 [atomics.types.generic]：原子类型必须 cv 非限定（atomic<const T> ill-formed）。
// 本库不提供泛型 atomic<T>（C 类，docs/cxx14模拟-04 §3），且整型/指针/bool
// 特化只匹配非 cv 类型 → atomic<const int> 是不完整类型，实例化必须失败。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: static_check|incomplete type|undefined template
int main()
{
	cxx14::atomic<const int> a(0); // NEG-LINE: cv 限定的原子类型被拒绝
	return a.load();
}
