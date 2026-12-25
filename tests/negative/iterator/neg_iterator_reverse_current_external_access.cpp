#include <cxx14/iterator/iterator.hpp>

int main()
{
	int values[2] = {1, 2};
	cxx14::reverse_iterator<int*> rev(values + 2);
	int* p = rev.current;
	(void)p;
	return 0;
}
