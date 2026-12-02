// ===========================================================================
// src/tests/msvc/error_exception_header_smoke.cpp —— MSVC 的 exception_ptr
// 后端**集成冒烟**：只包含真实公共头 <cxx14/error/exception.hpp>，验证
// `#if _MSC_VER` 接入点把 <cxx14/detail/exception/msvc_exception.hpp> 正确
// 带进公共面（与独立后端测试互补）。
//
// 前提：公共头 <cxx14/error/exception.hpp> 还包含 core 组的
// <cxx14/type_traits/type_traits.hpp> 与 <cxx14/move/move.hpp>；MSVC 上这两
// 个头需要 core 组的编译器设施封装层（msvc-core 分支的
// src/include/cxx14/detail/compiler/compiler.hpp）先合入。因此在**纯基线**
// 上本 TU 不能编译属预期；在 core + exception 合并树上通过。
//
// 覆盖：make_exception_ptr / rethrow_exception / current_exception /
// exception_ptr 拷贝赋值 swap 与 bool/type 查询 / nested_exception 族 /
// 与 cxx14::exception、bad_exception、terminate_handler、set_terminate 别名
// 的共存（GNU 分支同样提供的 using 面）。
// ===========================================================================

#include <cstdio>

#if !defined(_MSC_VER) || !defined(_CPPUNWIND)

int
main()
{
  std::printf(
    "error_exception_header_smoke: SKIP（非 MSVC 或未开启 C++ 异常）\n");
  return 0;
}

#else // MSVC && _CPPUNWIND

#include <cxx14/error/exception.hpp>

#include <cstdio>
#include <stdexcept>
#include <string>
#include <typeinfo>

static int g_checks = 0;
static int g_failures = 0;

static void
check(bool ok, const char *what)
{
  ++g_checks;
  if (!ok)
    {
      ++g_failures;
      std::printf("FAIL: %s\n", what);
    }
}

int
main()
{
  // 公开别名面（GNU 分支同样提供；MSVC 分支由 msvc_exception.hpp 给出）。
  cxx14::exception *__base = 0;
  (void)__base;
  cxx14::terminate_handler __th = 0;
  (void)__th;
  cxx14::bad_exception __be;
  check(std::string(__be.what()).size() != 0, "alias: bad_exception what");

  // make_exception_ptr + 类型查询 + rethrow。
  cxx14::exception_ptr __ep = cxx14::make_exception_ptr(
    std::runtime_error("smoke"));
  check(static_cast<bool>(__ep), "smoke: non-null");
  check(__ep.__cxa_exception_type() == &typeid(std::runtime_error),
        "smoke: type query");
  try
    {
      cxx14::rethrow_exception(__ep);
    }
  catch (const std::runtime_error &__e)
    {
      check(std::string(__e.what()) == "smoke", "smoke: rethrow payload");
    }
  catch (...)
    {
      check(false, "smoke: wrong type");
    }

  // current_exception + 拷贝/赋值/swap。
  cxx14::exception_ptr __caught;
  try
    {
      throw std::logic_error("caught");
    }
  catch (...)
    {
      __caught = cxx14::current_exception();
    }
  cxx14::exception_ptr __copy(__caught);
  cxx14::exception_ptr __empty;
  __copy.swap(__empty);
  check(__copy == cxx14::exception_ptr(), "smoke: swap nulled lhs");
  check(static_cast<bool>(__empty), "smoke: swap moved rhs");
  check(__empty == __caught, "smoke: swap preserves same exception");

  // nested_exception 族。
  bool __nested_ok = false;
  try
    {
      try
        {
          throw std::runtime_error("inner");
        }
      catch (...)
        {
          cxx14::throw_with_nested(std::logic_error("outer"));
        }
    }
  catch (const std::logic_error &__e)
    {
      const cxx14::nested_exception *__ne =
        dynamic_cast<const cxx14::nested_exception *>(&__e);
      __nested_ok = __ne != 0 && static_cast<bool>(__ne->nested_ptr());
    }
  catch (...)
    {
      __nested_ok = false;
    }
  check(__nested_ok, "smoke: nested_exception");

  std::printf("error_exception_header_smoke: %d checks, %d failures\n",
              g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}

#endif // _MSC_VER && _CPPUNWIND
