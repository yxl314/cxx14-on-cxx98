#include <cxx14/chrono/chrono.hpp>

int main()
{
	int x = cxx14::chrono::duration_cast<int>(cxx14::chrono::seconds(1));
	(void)x;
	return 0;
}
