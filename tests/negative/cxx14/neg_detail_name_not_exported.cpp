// 伞头契约：GCC 6.4 源内部实现名（_Rb_tree/_Hashtable 一族）不得 alias 到
// cxx14:: 顶层 —— 容器支撑层只在 detail::container 与文档化的
// cxx14::container::* 内部契约面暴露（container.hpp「owner 内部契约」）。
// NEG-EXPECT: is not a member|no member named|has not been declared|no template named
#include <cxx14/cxx14.hpp>

void case_detail_toplevel_alias()
{
	(void)sizeof(cxx14::_Rb_tree<int, int, int *, int>); // NEG-LINE
}
