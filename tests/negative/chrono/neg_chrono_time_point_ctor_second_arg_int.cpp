#include <cxx14/chrono/chrono.hpp>

int main()
{
	typedef cxx14::chrono::time_point<cxx14::chrono::system_clock,
	                                  cxx14::chrono::seconds> tp_seconds;
	typedef cxx14::chrono::time_point<cxx14::chrono::system_clock,
	                                  cxx14::chrono::milliseconds> tp_milliseconds;
	tp_milliseconds tp(tp_seconds(cxx14::chrono::seconds(1)), 0);
	(void)tp;
	return 0;
}
