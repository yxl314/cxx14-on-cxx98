/* 负向用例（C 类 #49）：C++98 无 nullptr_t 类型 → cxx14::nullptr_t 不提供。
 * 契约：docs/test-contract/functional.md #49（function(nullptr_t) 构造，C 类）。
 * 期望：编译失败（nullptr_t 未声明）。
 */
// NEG-EXPECT: (nullptr_t.*(not a member|has not been declared)|not declared|nullptr_t.*not|no type named .nullptr_t.)
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-LINE: C++98 无 nullptr_t 类型
  cxx14::nullptr_t p = 0;
  (void)p;
  return 0;
}
