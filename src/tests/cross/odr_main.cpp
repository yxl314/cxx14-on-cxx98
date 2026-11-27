// 3 TU 链接：验证内联函数 static 局部变量全程序共用一个实例。
#include "odr_common.hpp"
#include <cstdio>
int cross_tu1(); int cross_tu2(); int cross_tu3();
int main()
{
	int ok = cross_tu1() && cross_tu2() && cross_tu3();
	int counter = cross_odr_static_counter(); // 前 3 次已在各 TU 中调用
	std::printf("odr_main: tu_ok=%d counter=%d expect_counter=4\n", ok, counter);
	return (ok && counter == 4) ? 0 : 1;
}
