#include <cxx14/iterator/iterator.hpp>
#include <vector>

int main()
{
	std::vector<int> v(3, 1);
	return (int)cxx14::size(v);
}
