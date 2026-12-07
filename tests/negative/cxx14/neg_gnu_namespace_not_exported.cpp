// 伞头契约：GNU libstdc++ 专有的 __gnu_cxx::new_allocator 名字不进入公开面
// （本库公开分配器是 C++11 的 cxx14::allocator；README 声明零 GNU 专有扩展依赖）。
// NEG-EXPECT: is not a member|no member named|has not been declared|no type named|no template named
#include <cxx14/cxx14.hpp>

void case_gnu_cxx_new_allocator()
{
	(void)sizeof(cxx14::__gnu_cxx::new_allocator<int>); // NEG-LINE
}
