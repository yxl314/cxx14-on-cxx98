// 占位符 _1 要求调用时至少 1 个实参；零实参调用 bind(f, _1)() 必须失败。
#include <cxx14/functional/functional.hpp>

static int id(int x) { return x; }

// NEG-EXPECT: no match for call|no matching function|cannot convert
int main()
{
	cxx14::bind(id, cxx14::placeholders::_1)(); // NEG-LINE: 占位符所需实参缺失
	return 0;
}
