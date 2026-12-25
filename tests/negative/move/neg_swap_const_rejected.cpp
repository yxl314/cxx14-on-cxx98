#include <cxx14/move/move.hpp>

struct ConstSwapType
{
	int v;
	explicit ConstSwapType(int x) : v(x) {}
	ConstSwapType(const ConstSwapType &o) : v(o.v) {}
};

int main()
{
	const ConstSwapType a(1);
	const ConstSwapType b(2);
	cxx14::swap(a, b);
	return 0;
}
