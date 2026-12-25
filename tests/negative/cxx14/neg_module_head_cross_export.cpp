#include <cxx14/move/move.hpp>

void case_move_head_does_not_export_container()
{
	(void)sizeof(cxx14::vector<int>);
}
