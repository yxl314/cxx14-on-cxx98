// C++14 [time.point.cast] 20.11.6.10：time_point_cast 的 ToDur 必须是 duration。
#include <cxx14/chrono/chrono.hpp>

// NEG-EXPECT: no matching function|no match for
int main()
{
	cxx14::chrono::system_clock::time_point tp;
	int x = (int)cxx14::chrono::time_point_cast<int>(tp).time_since_epoch().count(); // NEG-LINE
	(void)x;
	return 0;
}
