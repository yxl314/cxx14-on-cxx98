#include <cxx14/type_traits/type_traits.hpp>

typedef cxx14::aligned_union<16>::type tt_neg_union_zero;
int main() { return 0; }
