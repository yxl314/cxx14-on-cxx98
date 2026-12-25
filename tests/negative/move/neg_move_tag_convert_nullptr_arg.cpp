#include <cxx14/move/move.hpp>

#include <cstddef>

struct base
{
	int value;
	explicit base(int v = 0) : value(v) { }
};

struct derived : base
{
	int extra;
	explicit derived(int v = 0, int e = 0) : base(v), extra(e) { }
};

int main()
{
	derived d(3, 1);
	cxx14::tag<derived> td(d);
	cxx14::tag<base> t(td, static_cast<std::nullptr_t>(0));
	return t.get().value;
}
