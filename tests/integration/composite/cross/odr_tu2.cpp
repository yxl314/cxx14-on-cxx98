#include "odr_common.hpp"
int cross_tu2()
{
	cross_odr_static_counter();
	CrossOdrHolder h(22);
	return cross_odr_holder_value(h) == 22 ? 1 : 0;
}
