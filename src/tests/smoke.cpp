#include <cxx14/smart_ptr.h>
#include <cstdio>

int main()
{
	cxx14::unique_ptr<int> p(new int(1));
	cxx14::shared_ptr<int> s = cxx14::make_shared<int>(2);
	cxx14::weak_ptr<int> w = s;
	std::printf("p=%d s=%d w=%d ver=%s\n", *p, *s, *w.lock(),
	            cxx14::smart_ptr_module_version());
	return 0;
}
