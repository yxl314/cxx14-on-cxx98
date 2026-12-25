#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<int> p(new double(1.5));
	(void)p;
	return 0;
}
