#include <cxx14/smart_ptr/smart_ptr.hpp>

void case_nullptr_t_not_at_cxx14_scope()
{
	cxx14::nullptr_t __p = 0;
	(void)__p;
}
