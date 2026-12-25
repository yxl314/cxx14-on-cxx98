#include <cxx14/error/error.hpp>

int main()
{
	cxx14::bad_array_new_length error;
	return error.what() == 0 ? 0 : 1;
}
