#include <cxx14/algorithm/algorithm.hpp>

int main()
{
	int a = 1, b = 2, c = 3;
	int v = cxx14::min({a, b, c});
	(void)cxx14::max({a, b, c});
	(void)cxx14::minmax({a, b, c});
	return v;
}
