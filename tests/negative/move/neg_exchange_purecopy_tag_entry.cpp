#include <cxx14/move/move.hpp>

struct PureCopy2
{
	int v;
	explicit PureCopy2(int x) : v(x) {}
	PureCopy2(const PureCopy2 &o) : v(o.v) {}
	PureCopy2 &operator=(const PureCopy2 &o)
	{
		v = o.v;
		return *this;
	}
};

int main()
{
	PureCopy2 a(1);
	PureCopy2 b(2);
	cxx14::rvalue<PureCopy2> old = cxx14::exchange(a, cxx14::move(b));
	(void)old;
	return 0;
}
