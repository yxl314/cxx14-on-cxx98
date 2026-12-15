/* 公开面收缩（1.0.3，extra-audit A1）：chrono 头不再把宿主
 * std::numeric_limits 注入 cxx14 命名空间；本库没有 <limits> 模块。 */
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type
#include <cxx14/chrono/chrono.hpp>

void case_numeric_limits_not_at_cxx14_scope()
{
	(void)sizeof(cxx14::numeric_limits<int>); // NEG-LINE
}
