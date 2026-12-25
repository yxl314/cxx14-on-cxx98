#include <cxx14/iterator/iterator.hpp>

int main()
{
	int __a[4] = {1, 2, 3, 4};
	int* __p = __a;
	cxx14::advance(__p);
	return 0;
}
