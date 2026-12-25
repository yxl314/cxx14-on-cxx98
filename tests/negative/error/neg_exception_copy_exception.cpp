#include <cxx14/error/error.hpp>

int main()
{
	cxx14::exception_ptr p = cxx14::copy_exception(1);
	return p ? 1 : 0;
}
