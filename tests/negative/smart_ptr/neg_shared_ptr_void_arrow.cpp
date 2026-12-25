#include <cxx14/smart_ptr/smart_ptr.hpp>
struct A { int m; };
int main()
{
	cxx14::shared_ptr<void> p;
	return p->m;
}
