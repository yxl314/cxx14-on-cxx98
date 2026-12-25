#include <cxx14/chrono/chrono.hpp>

int main()
{
	cxx14::chrono::system_clock::time_point tp;
	int x = (int)cxx14::chrono::time_point_cast<int>(tp).time_since_epoch().count();
	(void)x;
	return 0;
}
