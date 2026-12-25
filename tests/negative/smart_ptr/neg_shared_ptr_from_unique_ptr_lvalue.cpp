#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
	cxx14::unique_ptr<int> u(new int(1));
	cxx14::shared_ptr<int> sp(u);
	return sp.use_count();
}
