#include <cxx14/utility/utility.hpp>

struct MoveOnly
{
	MoveOnly() {}

  private:
	MoveOnly(const MoveOnly &);
	MoveOnly &operator=(const MoveOnly &);
};

void case_move_only()
{
	MoveOnly m;
	cxx14::pair<MoveOnly, int> p = cxx14::make_pair(m, 1);
	(void)p;
}
