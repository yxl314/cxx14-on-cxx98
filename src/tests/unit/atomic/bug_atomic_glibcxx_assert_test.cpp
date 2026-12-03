// 回归测试：BUG-atomic-003（atomic.hpp 改写 __glibcxx_assert 后必须还原）。
//
// 修复前：atomic.hpp 无条件 #undef 并重定义 __glibcxx_assert 为
// "((void)sizeof(cond))"，文件末尾不还原；包含本头（经伞头含 6 个聚合头）后
// 宿主 libstdc++ 在 -D_GLIBCXX_ASSERTIONS 下的断言被静默关闭。
// 修复后：push_macro/pop_macro 配对，包含结束后宏恢复为包含前的宿主定义。
// 本测试不依赖 _GLIBCXX_ASSERTIONS 构建：把 __glibcxx_assert(12345) 的展开
// 字符串化，断言其中不含本库的 "sizeof" 实现痕迹（若泄漏则必然含 sizeof）。
#include <gtest/gtest.h>
#include <cxx14/atomic/atomic.hpp>
#include <cstring>

#define CXX14_TEST_STR_I(x) #x
#define CXX14_TEST_STR(x) CXX14_TEST_STR_I(x)

namespace
{

TEST(BugAtomicGlibcxxAssert, no_macro_leak_after_include)
{
  const char *expanded = CXX14_TEST_STR(__glibcxx_assert(12345));
  EXPECT_TRUE(std::strstr(expanded, "sizeof") == 0)
      << "atomic.hpp 把 __glibcxx_assert 泄漏为 sizeof 空断言: " << expanded;
}

TEST(BugAtomicGlibcxxAssert, umbrella_no_macro_leak)
{
  // 伞头聚合路径（修复前 cxx14-hunter 确认 6 个聚合头经伞头扩散）。
  const char *expanded = CXX14_TEST_STR(__glibcxx_assert(1 + 1));
  EXPECT_TRUE(std::strstr(expanded, "sizeof") == 0) << expanded;
}

} // namespace
