// C++14 [time.duration]：duration 的 rep 本身不能是 duration（GCC 6.4 原文
// static_assert "rep cannot be a duration"）。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: incomplete type.*__chrono_assert_rep_not_duration
int main()
{
	cxx14::chrono::duration<cxx14::chrono::seconds> d; // NEG-LINE
	(void)d;
	return 0;
}
