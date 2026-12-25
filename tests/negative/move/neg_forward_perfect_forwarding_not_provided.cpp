#include <cxx14/move/move.hpp>

int main()
{
	int x = 1;
	(void)cxx14::forward<int&>(x);
	return 0;
}
