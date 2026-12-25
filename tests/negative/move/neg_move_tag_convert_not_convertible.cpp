#include <cxx14/move/move.hpp>

struct base
{
	int value;
	explicit base(int v = 0) : value(v) { }
};

struct other
{
	int w;
	explicit other(int x = 0) : w(x) { }
};

int main()
{
	other o(3);
	cxx14::tag<other> to(o);
	cxx14::tag<base> t(to);
	return t.get().value;
}
