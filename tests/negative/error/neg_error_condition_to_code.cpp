#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_code ec = cxx14::make_error_condition(cxx14::errc::invalid_argument);
	return ec.value();
}
