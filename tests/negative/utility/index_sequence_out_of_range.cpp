// 序列越界：tuple_element<I, 序列> 当 I >= size 时必须无匹配（与标准侧
// “序列没有第 I 个元素”的硬错一致），不得静默产出假值。
// NEG-EXPECT: incomplete (type|template)|undefined template|no type named
#include <cxx14/utility/utility.hpp>

typedef cxx14::make_index_sequence<3>::type seq3;
typedef cxx14::tuple_element<3, seq3>::type out_of_range; // NEG-LINE
