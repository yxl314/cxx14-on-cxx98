/* 负向用例：cxx14::result_of<F> 不提供（D 类：C++17 废弃/C++20 移除）
 *
 * 契约：C++17 废弃、C++20 移除 `result_of`；本库明确不模拟（替代：显式返回类型/自定义 trait）。
 * 做法：使用该废弃名字；若被提供则违背 D 类口径。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|does not name a template type|expected initializer before|no template named|no type named
typedef cxx14::result_of<int(int)>::type tt_neg_use;  // NEG-LINE: result_of（D 类）不提供
