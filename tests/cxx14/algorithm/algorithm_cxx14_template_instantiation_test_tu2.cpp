#include "algorithm_cxx14_template_instantiation_shared.hpp"

#include <cxx14/algorithm/algorithm.hpp>

template void cxx14::sort<int*>(int*, int*);
template void cxx14::sort<int*, algorithm_template_instantiation_test::Descending>(
    int*, int*, algorithm_template_instantiation_test::Descending);
template void cxx14::sort<int*, bool (*)(int, int)>(int*, int*, bool (*)(int, int));
template void cxx14::stable_sort<int*>(int*, int*);
template void cxx14::reverse<int*>(int*, int*);
template const int& cxx14::min<int>(const int&, const int&);
template const int& cxx14::max<int>(const int&, const int&);
template int cxx14::accumulate<int*, int>(int*, int*, int);
template int* cxx14::transform<int*, int*, algorithm_template_instantiation_test::Square>(
    int*, int*, int*, algorithm_template_instantiation_test::Square);

namespace algorithm_template_instantiation_test {

sort_int_fn tu2_sort_int_address()
{ return &cxx14::sort<int*>; }

sort_int_desc_fn tu2_sort_int_desc_address()
{ return &cxx14::sort<int*, Descending>; }

sort_int_fp_fn tu2_sort_int_fp_address()
{ return &cxx14::sort<int*, bool (*)(int, int)>; }

stable_sort_int_fn tu2_stable_sort_int_address()
{ return &cxx14::stable_sort<int*>; }

reverse_int_fn tu2_reverse_int_address()
{ return &cxx14::reverse<int*>; }

min_int_fn tu2_min_int_address()
{ return &cxx14::min<int>; }

max_int_fn tu2_max_int_address()
{ return &cxx14::max<int>; }

accumulate_int_fn tu2_accumulate_int_address()
{ return &cxx14::accumulate<int*, int>; }

transform_square_fn tu2_transform_square_address()
{ return &cxx14::transform<int*, int*, Square>; }

}
