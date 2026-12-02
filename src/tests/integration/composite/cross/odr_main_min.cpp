// 2 TU 链接（main + tu1）：最小 ODR 形态。
#include "odr_common.hpp"
#include <cstdio>
int cross_tu1();
int main()
{
	int ok = cross_tu1();
	int counter = cross_odr_static_counter(); // tu1 里已调用一次
	std::printf("odr_main_min: ok=%d counter=%d expect_counter=2\n", ok, counter);
	return (ok && counter == 2) ? 0 : 1;
}
