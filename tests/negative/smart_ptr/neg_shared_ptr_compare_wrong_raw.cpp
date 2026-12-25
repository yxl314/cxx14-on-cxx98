#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::shared_ptr<int> p;
	return p == (double*)0 ? 1 : 0;
}
