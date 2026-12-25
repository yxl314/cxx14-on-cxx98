#include <cxx14/chrono/chrono.hpp>

int main()
{
	cxx14::chrono::system_clock::time_point src(cxx14::chrono::milliseconds(1));
	cxx14::chrono::time_point<cxx14::chrono::steady_clock,
	                          cxx14::chrono::milliseconds> dst(src);
	(void)dst;
	return 0;
}
