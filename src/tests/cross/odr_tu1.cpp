#include "odr_common.hpp"
int cross_tu1()
{
	cross_odr_static_counter();
	CrossOdrHolder h(11);
	return cross_odr_holder_value(h) == 11 ? 1 : 0;
}
