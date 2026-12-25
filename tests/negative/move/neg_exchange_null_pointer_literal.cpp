#include <cxx14/move/move.hpp>

int main()
{
	int value = 1;
	int* pointer = &value;
	cxx14::exchange(pointer, 0);
	return pointer == 0 ? 0 : 1;
}
