#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::rvalue<cxx14::unique_ptr<int> > p =
		cxx14::make_unique<int[3]>();
	(void)p;
	return 0;
}
