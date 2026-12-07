/* 负向用例：cxx14::enable_if<false, T> 没有 ::type（B 类 SFINAE 契约）
 *
 * 契约：C++14 [meta.trans.other]：enable_if<B,T>::type 仅当 B 为 true 时存在；false 时必须无 type（SFINAE 的基础）。
 * 做法：实例化 `cxx14::enable_if<false, int>::type`；若存在 type 则 SFINAE 契约失效。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a type|no type named .type.
typedef cxx14::enable_if<false, int>::type tt_neg_use;  // NEG-LINE: enable_if<false> 不得有 type
