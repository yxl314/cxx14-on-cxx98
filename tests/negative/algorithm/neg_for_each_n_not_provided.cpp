#include <cxx14/algorithm/algorithm.hpp>

struct F
{
	void operator()(int) const {}
};

int main()
{
	int a[3] = {1, 2, 3};
	F f;
	cxx14::for_each_n(a, 3, f);
	return 0;
}
