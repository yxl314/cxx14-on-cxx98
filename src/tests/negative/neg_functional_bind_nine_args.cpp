// C++14 std::bind 的绑定实参个数只受实现上限约束；本移植按任务口径展开为
// 0~8 元定长重载，9 个绑定实参没有对应 bind 重载，必须编译失败（文档化边界）。
#include <cxx14/functional/functional.hpp>

static int sum(int a, int b, int c, int d, int e, int f, int g, int h, int i);
static int sum(int a, int b, int c, int d, int e, int f, int g, int h, int i)
{ return a + b + c + d + e + f + g + h + i; }

// NEG-EXPECT: no matching function for call to .bind|no match for call|cannot convert
int main()
{
	int v = 1;
	cxx14::bind(sum, v, v, v, v, v, v, v, v, v); // NEG-LINE: 9 个绑定实参超出 0~8 元支持档
	return 0;
}
