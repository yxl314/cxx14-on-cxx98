#include <cxx14/atomic/atomic.hpp>

int main()
{
	cxx14::atomic<int> a(1);
	cxx14::atomic<int> b(2);
	a = b;
	return a.load();
}
