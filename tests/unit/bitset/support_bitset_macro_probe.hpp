#ifndef CXX14_TESTS_BITSET_SUPPORT_MACRO_PROBE_HPP
#define CXX14_TESTS_BITSET_SUPPORT_MACRO_PROBE_HPP

#include <cxx14/bitset/bitset.hpp>

namespace bitset_macro_probe
{

const int CXX14_BITSET_BITS_PER_WORD = 1;
const int CXX14_BITSET_BITS_PER_ULL = 2;

int CXX14_BITSET_WORDS(int);

}

#endif
