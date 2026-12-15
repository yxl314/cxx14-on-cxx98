// 1.0.7 core 组 A 行复审探针公共设施。
//
// 每个探针可执行文件向 stdout 打印逐检查结果：
//   PROBE <key> PASS [detail]
//   PROBE <key> FAIL <detail>
//   SUMMARY pass=<n> fail=<n>
// key 由 review_core.py 映射到 classification/core.csv 的 A 行。
//
// 本目录是复审证据（docs/API分析/api-surface/a-review/probes/），不是库的
// tests/ 测试资产：允许直接包含宿主 <cstdint.h>/<wchar.h>、使用完整标准库，
// 以便与 GCC C++14 参考实现做对拍。
#ifndef AREVIEW_PROBE_COMMON_HPP
#define AREVIEW_PROBE_COMMON_HPP 1

#include <cstddef>
#include <cstdio>
#include <cstring>

namespace areview
{

inline int &pass_count()
{
  static int n = 0;
  return n;
}

inline int &fail_count()
{
  static int n = 0;
  return n;
}

inline void report(const char *key, bool ok, const char *detail)
{
  if (ok)
  {
    ++pass_count();
    std::printf("PROBE %s PASS\n", key);
  }
  else
  {
    ++fail_count();
    std::printf("PROBE %s FAIL %s\n", key, detail ? detail : "");
  }
}

inline void reportf(const char *key, bool ok, const char *fmt, double value)
{
  if (ok)
  {
    ++pass_count();
    std::printf("PROBE %s PASS\n", key);
  }
  else
  {
    ++fail_count();
    std::printf("PROBE %s FAIL ", key);
    std::printf(fmt, value);
    std::printf("\n");
  }
}

inline int finish()
{
  std::printf("SUMMARY pass=%d fail=%d\n", pass_count(), fail_count());
  return fail_count() == 0 ? 0 : 1;
}

// ---- 类型关系辅助（C++98） ----
template <typename A, typename B>
struct same_type
{
  enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
  enum { value = 1 };
};

template <typename A, typename B>
inline bool same_type_v()
{
  return same_type<A, B>::value != 0;
}

// 类型名（失败详情用；C++98 无 typeid().name() 的稳定跨平台名，用常量串代替）
template <typename A, typename B>
struct type_relation
{
  static const bool value = false;
  static const char *detail() { return "types differ"; }
};

template <typename A>
struct type_relation<A, A>
{
  static const bool value = true;
  static const char *detail() { return "same type"; }
};

// C++98 没有 std::is_same 的直接替代；对类类型用函数重载选择做同一性判定。
template <typename T>
struct tag
{
};

template <typename A, typename B>
inline bool is_same_by_overload(const tag<A> &, const tag<B> &)
{
  return false;
}

template <typename A>
inline bool is_same_by_overload(const tag<A> &, const tag<A> &)
{
  return true;
}

} // namespace areview

#endif // AREVIEW_PROBE_COMMON_HPP
