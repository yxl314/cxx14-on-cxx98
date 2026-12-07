// 伞头契约：C++17 名字（optional/any/variant/string_view）不提供 —— 伞头只聚合
// C++14 兼容层的 17 个模块（C 类：C++17 接口不实现）。
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type
#include <cxx14/cxx14.hpp>

void case_cxx17_optional()
{
	(void)sizeof(cxx14::optional<int>); // NEG-LINE
}
