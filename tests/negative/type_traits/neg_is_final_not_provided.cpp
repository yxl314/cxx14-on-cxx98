/* 负向用例：cxx14::is_final<T> 不提供（C 类：C++98 无 final 语义）。
 * 契约：C++14 [meta.unary.prop] 的 is_final 依赖 C++11 final 类语义，C++98 无法判定。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named
int tt_neg_use = cxx14::is_final<int>::value;  // NEG-LINE: is_final 不提供
