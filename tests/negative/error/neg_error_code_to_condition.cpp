#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_condition cond = cxx14::make_error_code(cxx14::errc::invalid_argument);
	return cond.value();
}
