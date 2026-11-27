// 回归（bug 修复 #1）：不完整类型不能做指针算术（T* + n 需要 sizeof(T)），
// atomic<T*>::fetch_add 必须 ill-formed；load/store/CAS 仍然合法。
#include <cxx14/atomic/atomic.hpp>

struct Incomplete;

// NEG-EXPECT: static_check
int main()
{
	cxx14::atomic<Incomplete*> p(0);
	p.fetch_add(1); // NEG-LINE: 不完整类型不支持 +n
	return 0;
}
