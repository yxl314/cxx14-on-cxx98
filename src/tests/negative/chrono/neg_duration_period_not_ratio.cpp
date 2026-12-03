// C++14 [time.duration] 20.11.5/1：duration 的 Period 必须是 ratio 的特化。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: incomplete type|invalid use of incomplete|implicit instantiation of undefined template
int main()
{
	cxx14::chrono::duration<int, int> d; // NEG-LINE
	(void)d;
	return 0;
}
