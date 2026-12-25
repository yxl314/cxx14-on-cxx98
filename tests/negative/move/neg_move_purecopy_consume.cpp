#include <cxx14/move/move.hpp>

struct PureCopy
{
	int v;
	explicit PureCopy(int x) : v(x) {}
	PureCopy(const PureCopy &o) : v(o.v) {}
};

int main()
{
	PureCopy x(1);
	PureCopy y(cxx14::move(x));
	return y.v;
}
