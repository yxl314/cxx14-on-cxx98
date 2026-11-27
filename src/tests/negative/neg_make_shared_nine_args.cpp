// ===========================================================================
// neg_make_shared_nine_args.cpp —— make_shared/allocate_shared 的元数上限是 8
//
// 规格来源：C++98 无变参模板，cxx14::make_shared / allocate_shared 展开为
// 0~8 元固定重载（对应 GCC 6.4 的变参版本；5~8 元档由固定元数宏生成）。
// 9 个实参没有匹配重载，必须编译失败，与 make_unique 的 9 元负例对称。
// ===========================================================================
// NEG-EXPECT: no matching function|too many arguments

#include <cxx14/smart_ptr/smart_ptr.hpp>

struct W
{
	W(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
	cxx14::shared_ptr<W> p = cxx14::make_shared<W>(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 超出 8 元上限
	(void)p;
	return 0;
}
