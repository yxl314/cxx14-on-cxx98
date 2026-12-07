/* 负向用例：cxx14::is_pod<T> 不提供（D 类：C++20 废弃）
 *
 * 契约：C++20 废弃 `is_pod`；本库 C++14 口径 D 类明确不模拟（内部近似用内建，不暴露名字）。
 * 做法：使用该废弃名字；若被提供则违背 D 类口径。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|does not name a template type|no template named
int tt_neg_use = cxx14::is_pod<int>::value;  // NEG-LINE: is_pod（D 类）不提供
