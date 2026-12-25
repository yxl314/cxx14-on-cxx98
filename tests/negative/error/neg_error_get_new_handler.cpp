#include <cxx14/error/error.hpp>

int main()
{
	cxx14::new_handler handler = cxx14::get_new_handler();
	return handler == 0 ? 0 : 1;
}
