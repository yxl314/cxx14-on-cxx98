#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	int* raw = new int(1);
	cxx14::weak_ptr<int> w(raw);
	delete raw;
	return 0;
}
