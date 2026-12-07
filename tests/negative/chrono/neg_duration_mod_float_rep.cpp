// B 类边界（docs/test-contract/chrono.md #51）：C++14 标准对浮点 rep 的
// duration::operator%=(rep) 是 SFINAE 无此重载（软失败）；本库为普通成员，
// 调用时函数体实例化错误（硬错误）。本用例锁定“浮点 rep 取模被拒绝”这一
// 已登记边界（合法程序行为一致，拒绝形态不同）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: invalid operands|no match for .*operator%|no viable
int main()
{
	cxx14::chrono::duration<double> d(10.0);
	d %= 3.0; // NEG-LINE
	return 0;
}
