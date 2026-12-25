#include <cxx14/atomic/atomic.hpp>

int main()
{
	int x = 0;
	const int v = cxx14::kill_dependency(x);
	(void)v;
	return 0;
}
