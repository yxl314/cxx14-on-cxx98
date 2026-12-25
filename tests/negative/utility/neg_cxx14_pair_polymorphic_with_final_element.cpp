#include <cxx14/utility/utility.hpp>

struct neg_final_poly_base
{
	virtual ~neg_final_poly_base() {}
	virtual int id() const { return 1; }
};

struct neg_final_poly_element final : neg_final_poly_base
{
	int id() const override { return 2; }
};

void case_pair_polymorphic_with_final_element()
{
	cxx14::pair<neg_final_poly_element, int> value((neg_final_poly_element()), 1);
	(void)dynamic_cast<void*>(&value);
}
