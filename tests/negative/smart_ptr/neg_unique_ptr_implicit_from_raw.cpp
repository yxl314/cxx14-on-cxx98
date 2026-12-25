#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::unique_ptr<int> p = new int(1);
	(void)p;
	return 0;
}
