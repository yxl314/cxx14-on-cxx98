#include <cxx14/atomic/atomic.hpp>

int main()
{
	int (cxx14::atomic<int>::*p)() const = &cxx14::atomic<int>::operator int;
	(void)p;
	return 0;
}
