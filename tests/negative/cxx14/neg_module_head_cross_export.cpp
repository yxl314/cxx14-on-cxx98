// 伞头契约：模块聚合头**只**导出本模块公开面，不越界聚合其它模块。只 include
// move 聚合头时，cxx14::vector（container 模块）必须不可用 —— 否则「两层公开面
// + 单头自足」契约退化为「每个头都是伞头」。
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type|no template named
#include <cxx14/move/move.hpp>

void case_move_head_does_not_export_container()
{
	(void)sizeof(cxx14::vector<int>); // NEG-LINE
}
