// C++14 [time.duration] 20.11.5/1：duration 的 rep 本身不能是 duration。
// 本库用未定义的断言模板特化表达（等价于标准库 static_assert）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: incomplete type|invalid use of incomplete|implicit instantiation of undefined template
int main()
{
	cxx14::chrono::duration<cxx14::chrono::seconds> d; // NEG-LINE
	(void)d;
	return 0;
}
