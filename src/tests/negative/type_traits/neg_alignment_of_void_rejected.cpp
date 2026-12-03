/* 负向用例：cxx14::alignment_of<void> 拒绝（B 类边界：std 对 void 无定义）
 *
 * 契约：C++14 [meta.unary.prop]：alignment_of<T> 要求 T 为完整对象类型或 void 的数组/引用以外的对象类型；`std::alignment_of<void>` 在 std 侧即硬错误（alignof(void) 非法）。
 * 做法：实例化 `cxx14::alignment_of<void>::value`；不得返回伪造值（历史 BUG-TT-009 曾返回 1）。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|invalid|incomplete type|alignof
int tt_neg_use = cxx14::alignment_of<void>::value;  // NEG-LINE: alignment_of<void> 必须拒绝
