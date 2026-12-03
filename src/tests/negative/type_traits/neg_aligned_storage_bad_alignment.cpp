/* 负向用例：cxx14::aligned_storage<L, A> 非法对齐拒绝（B 类边界）
 *
 * 契约：对齐桶为 1/2/4/8/16/32/64/128/256；A=3 不是合法对齐，必须编译期拒绝。
 * 做法：实例化 `cxx14::aligned_storage<1, 3>::type`；若静默给出类型则对齐契约失效。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: incomplete type|does not name a type|no type named .type.|alignment|implicit instantiation of undefined template
typedef cxx14::aligned_storage<1, 3>::type tt_neg_use;  // NEG-LINE: 非法对齐 3 必须拒绝
