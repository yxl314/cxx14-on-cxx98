#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_code ec = cxx14::errc{};
	return ec.value();
}
