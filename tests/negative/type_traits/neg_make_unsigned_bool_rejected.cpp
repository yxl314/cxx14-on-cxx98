/* 负向用例：cxx14::make_unsigned<bool> 拒绝（B 类边界）
 * 契约：C++14 [meta.trans.sign]：make_unsigned<T> 要求 T 为整型（bool 除外）或枚举；bool 必须拒绝。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a type|no type named .type.|make_unsigned
typedef cxx14::make_unsigned<bool>::type tt_neg_use;  // NEG-LINE: make_unsigned<bool> 必须拒绝
