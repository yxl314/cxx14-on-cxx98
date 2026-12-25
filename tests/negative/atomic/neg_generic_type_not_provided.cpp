#include <cxx14/atomic/atomic.hpp>

struct NotTrivial
{
	NotTrivial() { }
	NotTrivial(const NotTrivial &) { }
	int value;
};

int main()
{
	cxx14::atomic<NotTrivial> a;
	(void)a;
	return 0;
}
