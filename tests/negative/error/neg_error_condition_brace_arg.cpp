#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_condition ec(cxx14::errc::invalid_argument, {});
	return ec.value();
}
