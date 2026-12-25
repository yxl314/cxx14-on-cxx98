#include <cxx14/move/move.hpp>

int main()
{
	int a = 1;
	int b = 2;
	cxx14::swap(a, b);
	return a + b;
}
