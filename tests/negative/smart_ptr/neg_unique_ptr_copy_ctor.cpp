#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::unique_ptr<int> a(new int(1));
	cxx14::unique_ptr<int> b(a);
	(void)b;
	return 0;
}
