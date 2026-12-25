#include <cxx14/move/move.hpp>

struct MoveOnlyBoundary
{
	int v;
	explicit MoveOnlyBoundary(int x) : v(x) {}
	MoveOnlyBoundary(const cxx14::tag<MoveOnlyBoundary> &o) : v(o.get().v) { o.get().v = -1; }

private:
	MoveOnlyBoundary(const MoveOnlyBoundary &);
	MoveOnlyBoundary &operator=(const MoveOnlyBoundary &);
};

namespace cxx14
{
template <>
struct move_traits<MoveOnlyBoundary> : move_traits_base<MoveOnlyBoundary>
{
	enum
	{
		nothrow_move = 0
	};
};
}

int main()
{
	MoveOnlyBoundary x(1);
	MoveOnlyBoundary y(cxx14::move_if_noexcept(x));
	return y.v;
}
