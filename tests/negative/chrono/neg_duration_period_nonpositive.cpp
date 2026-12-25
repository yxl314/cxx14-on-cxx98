#include <cxx14/chrono/chrono.hpp>

int main()
{
	cxx14::chrono::duration<int, cxx14::ratio<-1, 2> > d;
	(void)d;
	return 0;
}
