// make_integer_sequence 的 N 形参类型是 _Tp（与 GCC 6.4 一致）；
// char 越界值 200 必须在编译期被拒绝（std C++14 侧因窄化同样拒绝）。
// NEG-EXPECT: incomplete (type|template)|undefined template|no type named
#include <cxx14/utility/utility.hpp>

typedef cxx14::make_integer_sequence<char, 200>::type bad_seq; // NEG-LINE
