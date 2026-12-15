/* 公开面收缩（1.0.3，extra-audit A2）：error 头不再把宿主 std::string
 * 注入 cxx14 命名空间；本库没有 <string> 模块。 */
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type
#include <cxx14/error/error.hpp>

void case_string_not_at_cxx14_scope()
{
	cxx14::string __text; // NEG-LINE
	(void)__text;
}
