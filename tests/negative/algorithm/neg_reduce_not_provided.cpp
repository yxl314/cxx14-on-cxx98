#include <cxx14/algorithm/algorithm.hpp>

int main()
{
	int a[3] = {1, 2, 3};
	int r = cxx14::reduce(a, a + 3);
	return r;
}
