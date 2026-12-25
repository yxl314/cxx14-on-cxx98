#include <cxx14/utility/utility.hpp>

typedef cxx14::make_index_sequence<3>::type seq3;
typedef cxx14::tuple_element<3, seq3>::type out_of_range;
