// C++14 [atomics.types.generic]：主模板（bool/浮点/UDT）没有 difference_type；
// 只有整型特化与指针特化有。取 atomic<double>::difference_type 必须失败。
#include <cxx14/atomic/atomic.hpp>

// NEG-EXPECT: difference_type
int main()
{
	cxx14::atomic<double> a(1.5);
	cxx14::atomic<double>::difference_type value = 0; // NEG-LINE: 主模板无 difference_type
	(void)value;
	return (int)a.load();
}
