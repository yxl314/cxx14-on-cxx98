#include <cxx14/move/move.hpp>

struct VolType
{
	int v;
	explicit VolType(int x) : v(x) {}
	VolType(const VolType &o) : v(o.v) {}
	VolType(const cxx14::tag<VolType> &o) : v(o.get().v) { o.get().v = -1; }
};

int main()
{
	VolType x(1);
	volatile VolType &vx = x;
	VolType y(cxx14::move(vx));
	return y.v;
}
