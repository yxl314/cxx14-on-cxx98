#include <cxx14/move/move.hpp>

struct ImplicitType
{
	int v;
	explicit ImplicitType(int x) : v(x) {}
	ImplicitType(const cxx14::tag<ImplicitType> &o) : v(o.get().v) {}
};

int main()
{
	ImplicitType x(1);
	cxx14::tag<ImplicitType> t = x;
	(void)t;
	return 0;
}
