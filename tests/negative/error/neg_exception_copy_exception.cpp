/* D 类（C++11 废弃）：copy_exception 由 make_exception_ptr 取代，cxx14 不提供。 */
#include <cxx14/error/error.hpp>

int main()
{
	cxx14::exception_ptr p = cxx14::copy_exception(1);  // NEG-LINE
	return p ? 1 : 0;
}
// NEG-EXPECT: is not a member of|has not been declared|no member named
