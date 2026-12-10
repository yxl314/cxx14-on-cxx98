/* 负向用例：cxx14::alignment_of<void> 拒绝（B 类边界：std 对 void 无定义）。
 * 契约：`std::alignment_of<void>` 在 std 侧即硬错误（alignof(void) 非法），不得返回伪造值。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|invalid|incomplete type|alignof
int tt_neg_use = cxx14::alignment_of<void>::value;  // NEG-LINE: alignment_of<void> 必须拒绝
