#include <cxx14/smart_ptr/smart_ptr.hpp>

enum legacy_order
{
	legacy_relaxed,
	legacy_seq_cst
};

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	cxx14::shared_ptr<int> q =
		cxx14::atomic_load(&p, legacy_seq_cst);
	(void)q;
	return 0;
}
