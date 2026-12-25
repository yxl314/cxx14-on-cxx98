#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::shared_ptr<void> p;
	int x = *p;
	return x;
}
