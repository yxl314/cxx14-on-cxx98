/* 负向用例：cxx14::aligned_storage<L, A> 超对齐桶拒绝（B 类边界）
 *
 * 契约：对齐桶上限 256；A=512 超出支持范围，必须编译期拒绝（文档化边界）。
 * 做法：实例化 `cxx14::aligned_storage<1, 512>::type`；若静默给出类型则边界失效。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: incomplete type|does not name a type|no type named .type.|alignment|implicit instantiation of undefined template
typedef cxx14::aligned_storage<1, 512>::type tt_neg_use;  // NEG-LINE: 超 256 对齐桶必须拒绝
