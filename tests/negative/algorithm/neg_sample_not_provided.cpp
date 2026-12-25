#include <cxx14/algorithm/algorithm.hpp>

int main()
{
	int src[5] = {1, 2, 3, 4, 5};
	int dst[2] = {0, 0};
	int n = cxx14::sample(src, src + 5, dst, dst + 2, src);
	return n;
}
