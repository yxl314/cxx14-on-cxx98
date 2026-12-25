#include <cxx14/cxx14.hpp>

using umbrella_neg_aligned_storage_alias = cxx14::aligned_storage_t<64, 64>;
using umbrella_neg_aligned_union_alias = cxx14::aligned_union_t<16, int>;
