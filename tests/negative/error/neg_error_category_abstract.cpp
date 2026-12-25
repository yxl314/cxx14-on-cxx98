#include <cxx14/error/error.hpp>

int main()
{
	cxx14::error_category category;
	return category.name() == 0 ? 1 : 0;
}
