/* 负向用例：cxx14::is_final<T> 不提供（C 类：C++98 无 final 语义）
 *
 * 契约：C++14 [meta.unary.prop] 的 `is_final` 依赖 C++11 final 类语义；C++98 无法判定，故不提供。
 * 做法：使用 `cxx14::is_final<int>`；C++98 无法诚实表达该判定。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named
int tt_neg_use = cxx14::is_final<int>::value;  // NEG-LINE: is_final 不提供
