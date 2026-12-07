/* 负向用例：cxx14::underlying_type<T> 对非枚举类型拒绝（B 类边界）
 *
 * 契约：C++14 [meta.trans.other]：underlying_type<T>::type 仅对枚举类型有定义。
 * 做法：实例化 `cxx14::underlying_type<int>::type`；必须拒绝。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: not an enumeration type|does not name a type|no type named .type.|only enumeration types have underlying types
typedef cxx14::underlying_type<int>::type tt_neg_use;  // NEG-LINE: 非枚举必须拒绝
