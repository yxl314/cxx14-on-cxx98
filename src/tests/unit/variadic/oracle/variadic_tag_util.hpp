// ===========================================================================
// oracle/variadic_tag_util.hpp —— tag 交互测试专用辅助（需先 include 伞头
// <cxx14/cxx14.hpp> 提供 move.hpp 的完整 tag 定义；本头不单独使用）。
// ===========================================================================
#ifndef CXX14_TESTS_VARIADIC_TAG_UTIL_HPP
#define CXX14_TESTS_VARIADIC_TAG_UTIL_HPP 1

namespace vtest
{

// ---- tag 消费端：验证 construct 原样透传 const tag<X>&（地址一致） ----

struct tag_consumer
{
  tag_source *addr;
  int value;
  explicit tag_consumer(const ::cxx14::tag<tag_source> &t)
      : addr(&t.get()), value(t.get().v)
  {
  }
};

} // namespace vtest

#endif // CXX14_TESTS_VARIADIC_TAG_UTIL_HPP
