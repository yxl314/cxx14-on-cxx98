// ===========================================================================
// neg_move_tag_default_ctor.cpp —— tag 不是可默认构造的普通值类型
//
// 规格来源（docs/cxx14兼容说明.md §4.2/§4.8）：
//   * tag<T> 只引用、不拥有，必须绑定到“被标记的那个对象”；
//   * 没有默认构造，不能伪造“空移动标记”或把 tag 当普通值默认初始化后再用。
// 本用例默认构造 tag<Buffer>，必须编译失败（诚实不可用，不提供空标记）。
// ===========================================================================
// NEG-EXPECT: no matching function for call to 'cxx14::tag|no matching constructor for initialization of 'cxx14::tag

#include <cxx14/move/move.hpp>

struct Buffer
{
	int handle;
	Buffer() : handle(0) { }
};

int main()
{
	cxx14::tag<Buffer> t; // NEG-LINE: tag 必须绑定对象，不能默认构造
	(void)t;
	return 0;
}
