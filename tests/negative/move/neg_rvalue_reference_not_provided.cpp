#include <cxx14/move/move.hpp>

int main()
{
	int x = 1;
	cxx14::rvalue<int &> bad(x);
	return bad.empty() ? 0 : 1;
}
