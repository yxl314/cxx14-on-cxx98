#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::shared_ptr<void> p((void*)0);
	(void)p;
	return 0;
}
