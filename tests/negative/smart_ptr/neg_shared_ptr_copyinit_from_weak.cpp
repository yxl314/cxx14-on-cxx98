#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::weak_ptr<int> w;
	cxx14::shared_ptr<int> p = w;
	return 0;
}
