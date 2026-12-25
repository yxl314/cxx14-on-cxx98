#include <cxx14/algorithm/algorithm.hpp>

struct Searcher
{
	template <typename It>
	int operator()(It, It) const { return 0; }
};

int main()
{
	int a[5] = {1, 2, 3, 4, 5};
	Searcher s;
	cxx14::search(a, a + 5, s);
	return 0;
}
