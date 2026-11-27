#include "odr_common.hpp"
int cross_tu3()
{
	cross_odr_static_counter();
	CrossOdrHolder h(33);
	return cross_odr_holder_value(h) == 33 ? 1 : 0;
}
