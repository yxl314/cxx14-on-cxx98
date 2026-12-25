#include <cxx14/functional/functional.hpp>

namespace functional_cxx14_decl_link_test
{

struct tu4_functor
{
	typedef int result_type;
	int operator()(int x) const { return x + 1; }
};

int tu4_result_of_standalone()
{
	typedef int (*fn_pointer)(int);
	typedef cxx14::result_of<fn_pointer(int)>::type fn_result;
	typedef cxx14::result_of<tu4_functor(int)>::type functor_result;
	fn_result a = 40;
	functor_result b = 2;
	return a + b;
}

}
