#include <cxx14/error/error.hpp>

#include <typeinfo>

int main()
{
	const cxx14::type_info &info = typeid(int);
	return static_cast<int>(info.hash_code());
}
