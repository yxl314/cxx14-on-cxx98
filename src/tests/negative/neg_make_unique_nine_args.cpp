// ===========================================================================
// neg_make_unique_nine_args.cpp —— make_unique 支持的元数上限是 8
//
// 规格来源：C++98 无变参模板，cxx14::make_unique 展开为 0~8 元固定重载
// （对应 GCC 6.4 的变参版本）；9 个实参没有匹配重载，必须编译失败。
// ===========================================================================
// NEG-EXPECT: no matching function|too many arguments

#include <cxx14/smart_ptr/smart_ptr.hpp>

struct W
{
	W(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
	cxx14::rvalue<cxx14::unique_ptr<W> > p =
		cxx14::make_unique<W>(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 超出 8 元上限
	(void)p;
	return 0;
}
