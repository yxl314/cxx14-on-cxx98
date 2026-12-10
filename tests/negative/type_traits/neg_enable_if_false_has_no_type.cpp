/* 负向用例：cxx14::enable_if<false, T> 没有 ::type（B 类 SFINAE 契约）。
* C++14 [meta.trans.other]：enable_if<B,T>::type 仅当 B 为 true 时存在。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a type|no type named .type.
typedef cxx14::enable_if<false, int>::type tt_neg_use;  // NEG-LINE: enable_if<false> 不得有 type
