// 伞头契约：initializer_list 属 C 类（C++98 不可诚实模拟），伞头不得凭空导出
// cxx14::initializer_list（负向锁定“确实没有”，见 docs/cxx14兼容说明.md）。
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type
#include <cxx14/cxx14.hpp>

void case_initializer_list()
{
	(void)sizeof(cxx14::initializer_list<int>); // NEG-LINE
}
