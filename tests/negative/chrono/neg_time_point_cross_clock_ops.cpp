#include <cxx14/chrono/chrono.hpp>

int main()
{
	cxx14::chrono::system_clock::time_point a;
	cxx14::chrono::steady_clock::time_point b;
	return (int)(a - b).count();
}
