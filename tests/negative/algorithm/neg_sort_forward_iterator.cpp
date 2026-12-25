#include <cxx14/algorithm/algorithm.hpp>
#include <list>

int main()
{
	std::list<int> l(3, 1);
	cxx14::sort(l.begin(), l.end());
	return 0;
}
