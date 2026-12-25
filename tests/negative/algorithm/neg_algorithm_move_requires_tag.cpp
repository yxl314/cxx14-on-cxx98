#include <cxx14/algorithm/algorithm.hpp>

struct PlainCopyable
{
	int v;
};

int main()
{
	PlainCopyable src[1];
	PlainCopyable dst[1];
	cxx14::move(src, src + 1, dst);
	return 0;
}
