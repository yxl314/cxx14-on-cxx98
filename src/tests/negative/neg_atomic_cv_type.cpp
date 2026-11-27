// C++14 [atomics.types.generic]：原子类型必须 cv 非限定（atomic<const T> ill-formed）。
// 本库用不完整类型 sizeof 的编译期断言拒绝，诊断里可见 static_check。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: static_check|incomplete type|undefined template
int main()
{
	cxx14::atomic<const int> a(0); // NEG-LINE: cv 限定的原子类型被拒绝
	return a.load();
}
