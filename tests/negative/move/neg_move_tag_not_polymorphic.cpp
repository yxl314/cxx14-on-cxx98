#include <cxx14/move/move.hpp>

int main()
{
	int value = 0;
	cxx14::tag<int> tagged(value);
	(void)dynamic_cast<void *>(&tagged);
	return 0;
}
