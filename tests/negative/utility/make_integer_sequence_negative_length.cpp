// 负长度序列必须被拒绝（对应 GCC static_assert(_Num >= 0)）。
// NEG-EXPECT: incomplete (type|template)|undefined template|no type named
#include <cxx14/utility/utility.hpp>

typedef cxx14::make_integer_sequence<int, -1>::type bad_seq; // NEG-LINE
