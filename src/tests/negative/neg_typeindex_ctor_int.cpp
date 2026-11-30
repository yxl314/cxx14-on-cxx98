// type_index 契约：只能由 type_info 构造；整数必须拒绝。
#include <cxx14/typeindex/typeindex.hpp>

// NEG-EXPECT: no matching|no match|cannot convert|invalid
int main()
{
	cxx14::type_index ti(42); // NEG-LINE: 42 不是 type_info
	(void)ti;
	return 0;
}
