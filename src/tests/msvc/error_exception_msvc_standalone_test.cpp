// ===========================================================================
// src/tests/msvc/error_exception_msvc_standalone_test.cpp —— MSVC（MS ABI /
// SEH）的 cxx14::exception_ptr 后端**独立**测试。
//
// 只包含公共聚合头 <cxx14/error/error.hpp>：P17 起 exception_ptr /
// nested_exception 是**唯一公共壳**（error/exception.hpp），内部操作经
// exception_ptr_ops 分发到 detail/platform/abi/msvc.hpp 的 ABI 原语；
// 本用例从公共面验证 MSVC（MS ABI / SEH）路径。
//
// 覆盖面（与任务清单逐项对应）：
//   1) current_exception()：catch 外为空、catch 内拿到动态类型；
//   2) exception_ptr 拷贝构造 / 拷贝赋值 / 成员 swap / 自由 swap / 移动
//      （cxx14::tag 载体）语义与引用计数；
//   3) make_exception_ptr()：std 异常类型与用户类型；
//   4) rethrow_exception()：保留动态类型、重抛后 exception_ptr 仍可用、
//      依赖异常（catch 内取出的 ptr 在 catch 外重抛）；
//   5) bool / 类型查询：operator! / 安全 bool / CXX14_EXCEPTION_TYPE_CXA()；
//   6) 跨线程传递：子线程捕获 → 主线程重抛 + 类型查询；
//   7) nested_exception 族（throw_with_nested / nested_ptr /
//      rethrow_if_nested）。
//
// 仅 MSVC 且开启 C++ 异常（_CPPUNWIND）时有意义；其它平台打印 SKIP 返回 0
// （与项目里其它平台分支测试同法，不伪造通过）。
// ===========================================================================

#include <cstdio>

#if !defined(_MSC_VER) || !defined(_CPPUNWIND)

int
main()
{
  std::printf(
    "error_exception_msvc_standalone_test: SKIP（非 MSVC 或未开启 C++ 异常）\n");
  return 0;
}

#else // MSVC && _CPPUNWIND

#include <cxx14/error/error.hpp>

#include <cstdio>
#include <stdexcept>
#include <string>
#include <thread>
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

struct user_error
{
  int code;
  explicit user_error(int c) : code(c) { }
};

struct base_error
{
  virtual ~base_error() { }
};

struct derived_error : base_error
{
  ~derived_error() { }
};

// ---------------------------------------------------------------------------
// 1) 空 exception_ptr
// ---------------------------------------------------------------------------
static void
test_empty()
{
  cxx14::exception_ptr __empty;
  check(!__empty, "empty: operator! true");
  check(!static_cast<bool>(__empty), "empty: safe bool false");
  check(__empty == cxx14::exception_ptr(), "empty: == default");
  check(__empty.CXX14_EXCEPTION_TYPE_CXA() == 0, "empty: type query null");

  cxx14::exception_ptr __from_zero(0);
  check(__from_zero == __empty, "empty: ctor from 0");
}

// ---------------------------------------------------------------------------
// 2) make_exception_ptr + rethrow_exception
// ---------------------------------------------------------------------------
static void
test_make_and_rethrow()
{
  cxx14::exception_ptr __ep =
    cxx14::make_exception_ptr(std::runtime_error("made"));
  check(static_cast<bool>(__ep), "make: non-null");
  check(__ep.CXX14_EXCEPTION_TYPE_CXA() == &typeid(std::runtime_error),
        "make: type query runtime_error (pointer)");
  check(__ep.CXX14_EXCEPTION_TYPE_CXA() != 0
          && *__ep.CXX14_EXCEPTION_TYPE_CXA() == typeid(std::runtime_error),
        "make: type query runtime_error (value)");

  try
    {
      // rethrow_exception 是 noreturn：这里只能通过 catch 继续。
      cxx14::rethrow_exception(__ep);
    }
  catch (const std::runtime_error &__e)
    {
      check(std::string(__e.what()) == "made", "rethrow: runtime_error what");
    }
  catch (...)
    {
      check(false, "rethrow: wrong dynamic type");
    }

  // 重抛不消耗 exception_ptr（标准语义：可再次重抛）。
  check(static_cast<bool>(__ep), "rethrow: ptr still non-null");
  try
    {
      cxx14::rethrow_exception(__ep);
    }
  catch (const std::runtime_error &)
    {
      check(true, "rethrow: second rethrow ok");
    }
  catch (...)
    {
      check(false, "rethrow: second rethrow wrong type");
    }

  // 用户类型 + 整数异常。
  cxx14::exception_ptr __ui = cxx14::make_exception_ptr(user_error(7));
  check(__ui.CXX14_EXCEPTION_TYPE_CXA() == &typeid(user_error),
        "make: type query user_error");
  try
    {
      cxx14::rethrow_exception(__ui);
    }
  catch (const user_error &__e)
    {
      check(__e.code == 7, "rethrow: user_error payload");
    }
  catch (...)
    {
      check(false, "rethrow: user_error wrong type");
    }

  cxx14::exception_ptr __int = cxx14::make_exception_ptr(42);
  check(__int.CXX14_EXCEPTION_TYPE_CXA() == &typeid(int), "make: type query int");
  try
    {
      cxx14::rethrow_exception(__int);
    }
  catch (int __v)
    {
      check(__v == 42, "rethrow: int payload");
    }
  catch (...)
    {
      check(false, "rethrow: int wrong type");
    }
}

// ---------------------------------------------------------------------------
// 3) current_exception + 动态类型
// ---------------------------------------------------------------------------
static void
test_current_exception()
{
  check(cxx14::current_exception() == cxx14::exception_ptr(),
        "current: null outside catch");

  cxx14::exception_ptr __ep;
  try
    {
      throw std::out_of_range("oor");
    }
  catch (...)
    {
      __ep = cxx14::current_exception();
    }
  check(static_cast<bool>(__ep), "current: non-null");
  check(__ep.CXX14_EXCEPTION_TYPE_CXA() == &typeid(std::out_of_range),
        "current: type query out_of_range");

  // 重抛保留动态类型（即使 catch 基类也能拿回原始类型）。
  cxx14::exception_ptr __derived;
  try
    {
      throw derived_error();
    }
  catch (const base_error &)
    {
      __derived = cxx14::current_exception();
    }
  check(__derived.CXX14_EXCEPTION_TYPE_CXA() == &typeid(derived_error),
        "current: dynamic type derived_error");
  try
    {
      cxx14::rethrow_exception(__derived);
    }
  catch (const base_error &__e)
    {
      check(typeid(__e) == typeid(derived_error),
            "current: rethrow dynamic type");
    }
  catch (...)
    {
      check(false, "current: rethrow base type failed");
    }
}

// ---------------------------------------------------------------------------
// 4) 拷贝 / 赋值 / swap / 移动
// ---------------------------------------------------------------------------
static cxx14::exception_ptr
make_runtime(const char *__what)
{
  return cxx14::make_exception_ptr(std::runtime_error(__what));
}

static void
test_copy_assign_swap()
{
  cxx14::exception_ptr __a = make_runtime("a");
  cxx14::exception_ptr __b(__a); // 拷贝构造：引用计数 +1
  check(__a == __b, "copy: equal");
  check(__b.CXX14_EXCEPTION_TYPE_CXA() == &typeid(std::runtime_error),
        "copy: type preserved");

  __a = cxx14::exception_ptr(); // 释放一份引用
  check(__a == cxx14::exception_ptr(), "assign: null");
  check(static_cast<bool>(__b), "assign: copy still alive");
  try
    {
      cxx14::rethrow_exception(__b);
    }
  catch (const std::runtime_error &__e)
    {
      check(std::string(__e.what()) == "a", "assign: copy rethrow");
    }
  catch (...)
    {
      check(false, "assign: copy wrong type");
    }

  // 成员 swap
  cxx14::exception_ptr __c = make_runtime("c");
  __b.swap(__c);
  check(__b.CXX14_EXCEPTION_TYPE_CXA() == &typeid(std::runtime_error),
        "swap: member type");
  try
    {
      cxx14::rethrow_exception(__b);
    }
  catch (const std::runtime_error &__e)
    {
      check(std::string(__e.what()) == "c", "swap: member payload");
    }
  catch (...)
    {
      check(false, "swap: member wrong type");
    }

  // 自由 swap（ADL）
  cxx14::exception_ptr __d;
  using cxx14::swap;
  swap(__b, __d);
  check(__b == cxx14::exception_ptr(), "swap: free nulled lhs");
  check(static_cast<bool>(__d), "swap: free moved rhs");

  // 移动（cxx14::tag 载体模拟 C++14 右值）
  cxx14::exception_ptr __moved(cxx14::move(__d));
  check(__d == cxx14::exception_ptr(), "move: source nulled");
  check(static_cast<bool>(__moved), "move: target non-null");
  cxx14::exception_ptr __assigned;
  __assigned = cxx14::move(__moved);
  check(__moved == cxx14::exception_ptr(), "move assign: source nulled");
  check(static_cast<bool>(__assigned), "move assign: target non-null");

  // 拷贝后销毁原对象，副本仍可重抛（引用计数正确性）。
  cxx14::exception_ptr __orig;
  {
    cxx14::exception_ptr __tmp = make_runtime("refcount");
    __orig = __tmp;
  }
  try
    {
      cxx14::rethrow_exception(__orig);
    }
  catch (const std::runtime_error &__e)
    {
      check(std::string(__e.what()) == "refcount", "refcount: copy rethrow");
    }
  catch (...)
    {
      check(false, "refcount: wrong type");
    }
}

// ---------------------------------------------------------------------------
// 5) 跨线程传递
// ---------------------------------------------------------------------------
static cxx14::exception_ptr g_thread_ep;
static bool g_thread_type_ok = false;
static bool g_thread_make_ok = false;

static void
thread_worker()
{
  try
    {
      throw std::runtime_error("from-thread");
    }
  catch (...)
    {
      g_thread_ep = cxx14::current_exception();
      g_thread_type_ok =
        g_thread_ep.CXX14_EXCEPTION_TYPE_CXA() == &typeid(std::runtime_error);
    }
  g_thread_make_ok =
    cxx14::make_exception_ptr(user_error(9)).CXX14_EXCEPTION_TYPE_CXA()
    == &typeid(user_error);
}

static void
test_cross_thread()
{
  std::thread __t(thread_worker);
  __t.join();

  check(g_thread_type_ok, "cross-thread: type query in worker");
  check(g_thread_make_ok, "cross-thread: make in worker");
  check(static_cast<bool>(g_thread_ep), "cross-thread: ptr non-null in main");
  check(g_thread_ep.CXX14_EXCEPTION_TYPE_CXA() == &typeid(std::runtime_error),
        "cross-thread: type query in main");
  try
    {
      cxx14::rethrow_exception(g_thread_ep);
    }
  catch (const std::runtime_error &__e)
    {
      check(std::string(__e.what()) == "from-thread",
            "cross-thread: rethrow payload");
    }
  catch (...)
    {
      check(false, "cross-thread: wrong type");
    }
}

// ---------------------------------------------------------------------------
// 6) nested_exception 族
// ---------------------------------------------------------------------------
static void
test_nested()
{
  cxx14::exception_ptr __outer;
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
      __outer = cxx14::current_exception();
      check(std::string(__e.what()) == "outer", "nested: outer what");
      const cxx14::nested_exception *__ne =
        dynamic_cast<const cxx14::nested_exception *>(&__e);
      check(__ne != 0, "nested: dynamic cast");
      check(__ne && static_cast<bool>(__ne->nested_ptr()),
            "nested: nested_ptr non-null");
    }
  catch (...)
    {
      check(false, "nested: wrong outer type");
    }

  // rethrow_if_nested 重抛内层异常。
  bool __rethrown = false;
  try
    {
      try
        {
          cxx14::rethrow_exception(__outer);
        }
      catch (const std::logic_error &__e)
        {
          cxx14::rethrow_if_nested(__e);
        }
    }
  catch (const std::runtime_error &__e)
    {
      __rethrown = std::string(__e.what()) == "inner";
    }
  catch (...)
    {
      __rethrown = false;
    }
  check(__rethrown, "nested: rethrow_if_nested inner");
}

// ---------------------------------------------------------------------------
int
main()
{
  std::printf("error_exception_msvc_standalone_test: _MSC_VER=%d\n", _MSC_VER);

  test_empty();
  test_make_and_rethrow();
  test_current_exception();
  test_copy_assign_swap();
  test_cross_thread();
  test_nested();

  std::printf("error_exception_msvc_standalone_test: %d checks, %d failures\n",
              g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}

#endif // _MSC_VER && _CPPUNWIND
