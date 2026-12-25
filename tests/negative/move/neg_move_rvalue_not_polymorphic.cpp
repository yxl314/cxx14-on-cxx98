#include <cxx14/move/move.hpp>

int main()
{
	int value = 0;
	cxx14::rvalue<int> holder(value);
	(void)dynamic_cast<void *>(&holder);
	return 0;
}
