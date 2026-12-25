#include <cxx14/iterator/iterator.hpp>
#include <sstream>

struct alignas(64) PinnedNoCopy
{
	int value;

	constexpr PinnedNoCopy() : value(0) {}
	PinnedNoCopy(const PinnedNoCopy &) = delete;
	PinnedNoCopy &operator=(const PinnedNoCopy &) = delete;
};

std::istream &operator>>(std::istream &in, PinnedNoCopy &value)
{
	return in >> value.value;
}

int main()
{
	std::istringstream in("1");
	cxx14::istream_iterator<PinnedNoCopy> it(in);
	cxx14::istream_iterator<PinnedNoCopy> copy(it);
	(void)copy;
	return 0;
}
