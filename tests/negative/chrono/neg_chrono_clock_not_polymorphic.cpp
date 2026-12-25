#include <cxx14/chrono/chrono.hpp>

int main()
{
	cxx14::chrono::system_clock clk;
	(void)dynamic_cast<void *>(&clk);
	return 0;
}
