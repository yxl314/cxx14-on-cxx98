#include <cxx14/atomic/atomic.hpp>

int main()
{
	const int order = static_cast<int>(cxx14::memory_order_seq_cst);
	(void)order;
	return 0;
}
