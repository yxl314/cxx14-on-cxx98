#include <cxx14/move/move.hpp>

struct TempType
{
	int v;
	explicit TempType(int x) : v(x) {}
};

int main()
{
	return (int)cxx14::move(TempType(1)).get().v;
}
