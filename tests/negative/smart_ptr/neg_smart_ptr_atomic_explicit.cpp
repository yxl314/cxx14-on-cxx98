#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	cxx14::shared_ptr<int> q =
		cxx14::atomic_load_explicit(&p, 0);
	(void)q;
	return 0;
}
