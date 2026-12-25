#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	volatile cxx14::shared_ptr<int>* vp = &p;
	cxx14::shared_ptr<int> q = cxx14::atomic_load(vp);
	(void)q;
	return 0;
}
