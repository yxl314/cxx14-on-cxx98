#include <cxx14/iterator/iterator.hpp>
#include <sstream>

struct alignas(64) PinnedNoExtract
{
	int value;

	constexpr PinnedNoExtract() : value(0) {}
};

int main()
{
	std::istringstream in("1");
	cxx14::istream_iterator<PinnedNoExtract> it(in);
	(void)it;
	return 0;
}
