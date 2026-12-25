#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new int(1));
	bool u = p.unique();
	(void)u;
	(void)p;
	return 0;
}
