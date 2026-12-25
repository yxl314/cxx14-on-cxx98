#include <cxx14/move/move.hpp>

struct NoCopyNoMove
{
	int v;
	explicit NoCopyNoMove(int x) : v(x) {}

private:
	NoCopyNoMove(const NoCopyNoMove &);
	NoCopyNoMove &operator=(const NoCopyNoMove &);
};

int main()
{
	NoCopyNoMove a(1);
	NoCopyNoMove b(2);
	cxx14::swap(a, b);
	return 0;
}
