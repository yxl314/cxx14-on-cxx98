#include <cxx14/smart_ptr/smart_ptr.hpp>
struct A { int a; };
struct B { int b; };
int main()
{
	cxx14::unique_ptr<A> p(new B);
	return 0;
}
