#include <cxx14/functional/functional.hpp>

namespace functional_cxx14_decl_link_test
{

int tu5_ref_cref_standalone()
{
	int x = 13;
	const int cx = 17;
	cxx14::reference_wrapper<int> r = cxx14::ref(x);
	cxx14::reference_wrapper<const int> c = cxx14::cref(cx);
	cxx14::reference_wrapper<int> rr = cxx14::ref(r);
	return r.get() + c.get() + rr.get();
}

}
