// ===========================================================================
// src/tests/shared_ptr_bug_ref_deleter_test.cpp
//
// 【缺陷回归】unique_ptr<Y, D&>（引用型删除器）转换成 shared_ptr 时，删除器
// 若把指针对参数声明为**非 const 左值引用**（`void operator()(Y*&)`），
// cxx14 移植版编译失败。
//
// 根因：GCC 6.4 用 std::reference_wrapper<D> 归一化引用型删除器，其
// operator() 以完美转发把 shared_ptr 控制块内的指针成员（左值）传给删除器；
// C++98 没有完美转发，移植版的 reference_wrapper::operator()(const _A&)
// 只传 const _A&，删除器签名 `operator()(Y*&)` 无法绑定 → 编译期报错。
// 修复：detail/ext_shim.hpp 的 reference_wrapper 增加 operator()(_A&) 重载，
// 左值实参按非 const 左值传递（右值/const 仍走 const _A& 重载）。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror -pthread
//           -I src/include src/tests/shared_ptr_bug_ref_deleter_test.cpp -o
//           /tmp/t
// ===========================================================================

#include <cstdio>

#include <cxx14/smart_ptr/smart_ptr.hpp>

static int g_checks = 0;
static int g_failures = 0;

static void
check_impl(bool __ok, const char *__what, int __line)
{
  ++g_checks;
  if (!__ok)
    {
      ++g_failures;
      std::printf("FAIL line %d: %s\n", __line, __what);
    }
}

#define CHECK(expr) check_impl((expr), #expr, __LINE__)

// 指针“非 const 左值引用”删除器：同时验证删除器可以把指针成员置空。
struct RefDeleter
{
  int *seen;
  int calls;
  RefDeleter() : seen(0), calls(0) {}
  void
  operator()(int *&__p)
  {
    ++calls;
    seen = __p;
    delete __p;
    __p = 0;
  }
};

// 值删除器（对照组）：C++98 移植版一直支持。
struct ValueDeleter
{
  int *seen;
  int calls;
  ValueDeleter() : seen(0), calls(0) {}
  void
  operator()(int *__p)
  {
    ++calls;
    seen = __p;
    delete __p;
  }
};

static void
test_ref_deleter_from_unique_ptr()
{
  RefDeleter d;
  cxx14::unique_ptr<int, RefDeleter &> up(new int(11), d);
  CHECK(up.get() != 0);

  cxx14::shared_ptr<int> sp(cxx14::move(up));
  CHECK(up.get() == 0);
  CHECK(sp.get() != 0);
  CHECK(sp.use_count() == 1);
  CHECK(*sp == 11);
  CHECK(d.calls == 0);

  int *raw = sp.get();
  sp.reset();
  CHECK(d.calls == 1);
  CHECK(d.seen == raw);
}

static void
test_value_deleter_from_unique_ptr()
{
  ValueDeleter d;
  cxx14::unique_ptr<int, ValueDeleter> up(new int(22));
  cxx14::shared_ptr<int> sp(cxx14::move(up));
  CHECK(sp.get() != 0);
  int *raw = sp.get();
  sp.reset();
  CHECK(d.calls == 0); // 值删除器是拷贝进控制块的，不是同一个对象
  CHECK(raw != 0);
}

int
main()
{
  test_ref_deleter_from_unique_ptr();
  test_value_deleter_from_unique_ptr();

  std::printf("shared_ptr_bug_ref_deleter_test: %d checks, %d failures\n",
              g_checks,
              g_failures);
  return g_failures == 0 ? 0 : 1;
}
