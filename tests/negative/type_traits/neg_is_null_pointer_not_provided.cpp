/* 负向用例：cxx14::is_null_pointer<T> 不提供（C 类：C++98 无 nullptr_t）
 *
 * 契约：C++14 [meta.unary.prop] 的 `is_null_pointer` 判定 nullptr_t；C++98 无该类型，恒 false 属误导，故不提供。
 * 做法：使用 `cxx14::is_null_pointer<int>`；若被提供则可能是恒 false 的误导实现。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|does not name a template type|no template named
int tt_neg_use = cxx14::is_null_pointer<int>::value;  // NEG-LINE: is_null_pointer 不提供
