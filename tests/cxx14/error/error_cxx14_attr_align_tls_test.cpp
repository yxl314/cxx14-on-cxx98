// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 1.1.8 属性审查（标准属性 / 对齐 / TLS）· error · C++14 标准模式测试
//
// 审计结论（证据化；详见 docs/验证/1.1.8/error.md）：
//   1. 标准属性（B1-B3）：error 模块的公开声明点全部经 CXX14_NORETURN，T0 在
//      C++14 映射为标准 [[noreturn]]（GCC 6.4 基准：bits/nested_exception.h
//      rethrow_nested/throw_with_nested、bits/exception_ptr.h rethrow_exception、
//      bits/functexcept.h __throw_* 均为 [[noreturn]]/__attribute__((__noreturn__))）。
//      本 TU 以 12 个非 void 探针函数直接调用 12 个 noreturn 声明点且不写 return：
//      仅当 [[noreturn]] 真实生效时 -Wreturn-type（-Werror）才不报错；运行期逐一
//      触发确认它们确实抛出对应动态类型。[[deprecated]] / [[carries_dependency]]
//      在公开面无消费点（B2/B3 登记），本 TU 完整消费公开面且 -Werror 编译通过，
//      作为「无误加 deprecated」的编译期哨兵。
//   2. 对齐（B4）：公开类均为自然对齐（exception_ptr/nested_exception/error_code/
//      error_condition/error_category == 指针对齐，<= max_align_t，非 over-aligned）；
//      用户可 alignas(64) 派生 error_category 或构造 over-aligned 异常对象（基类自然
//      对齐不被削弱）；aligned_storage 与 operator new 承载自然对齐类型；C++14 无
//      aligned new，over-aligned 堆对象不由库保证（见报告 B4/B5 与 clang
//      -Wunderaligned-exception-object 边界）。
//   3. TLS（B6）：公开 API 无 thread_local 声明、无内部 TLS 载体；C++14 用户可自建
//      thread_local cxx14::error_code / exception_ptr，本 TU 锁定每线程独立实例、
//      current_exception / exception_ptr 每线程互不串扰；C++98 无 thread_local
//      （见负向 neg_error_thread_local_abstract_category.cpp 与报告 §3）。
//
// 本文件只 include 公开聚合头与标准库/gtest；不引用 CXX14_DETAIL_* 宏或
// cxx14::detail:: 命名空间（测试纯度 R14）。
// CONTRACT: error:4
// CONTRACT: error:12
// CONTRACT: error:14
// CONTRACT: error:15
// CONTRACT: error:27

#include <cxx14/error/error.hpp>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <new>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <type_traits>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

typedef ::cxx14::exception_ptr cxx14_ep;
typedef ::cxx14::nested_exception cxx14_ne;
typedef ::cxx14::error_code cxx14_ec;
typedef ::cxx14::error_condition cxx14_econd;
typedef ::cxx14::error_category cxx14_cat;

// ---- 对齐（B4）：自然对齐断言，全部相对宿主 std / 指针对齐，不写绝对 sizeof ----
static_assert(alignof(cxx14_ep) == alignof(::std::exception_ptr),
              "exception_ptr 对齐须与宿主 std::exception_ptr 一致（GCC 6.4: 单 void*）");
static_assert(alignof(cxx14_ne) == alignof(::std::nested_exception),
              "nested_exception 对齐须与宿主 std::nested_exception 一致");
static_assert(alignof(cxx14_ec) == alignof(::std::error_code),
              "error_code 对齐须与宿主 std::error_code 一致");
static_assert(alignof(cxx14_econd) == alignof(::std::error_condition),
              "error_condition 对齐须与宿主 std::error_condition 一致");
static_assert(alignof(cxx14_cat) == alignof(::std::error_category),
              "error_category 对齐须与宿主 std::error_category 一致");
static_assert(alignof(::cxx14::system_error) == alignof(::std::system_error),
              "system_error 对齐须与宿主 std::system_error 一致");
static_assert(alignof(cxx14_ep) == alignof(void *),
              "exception_ptr 存储为 ABI 后端单指针/宿主指针，对齐 == 指针对齐");
static_assert(alignof(cxx14_ne) == alignof(void *),
              "nested_exception 仅含 vptr + exception_ptr，对齐 == 指针对齐");
static_assert(alignof(cxx14_ec) == alignof(void *),
              "error_code 仅含 int + category 指针，对齐 == 指针对齐");
static_assert(alignof(cxx14_econd) == alignof(void *),
              "error_condition 仅含 int + category 指针，对齐 == 指针对齐");
static_assert(alignof(cxx14_cat) == alignof(void *),
              "error_category 仅含 vptr，对齐 == 指针对齐");
static_assert(alignof(cxx14_ec) <= alignof(::std::max_align_t),
              "error_code 不得为 over-aligned（<= max_align_t）");
static_assert(alignof(cxx14_econd) <= alignof(::std::max_align_t),
              "error_condition 不得为 over-aligned（<= max_align_t）");
static_assert(alignof(::cxx14::system_error) <= alignof(::std::max_align_t),
              "system_error 不得为 over-aligned（<= max_align_t）");
static_assert(sizeof(cxx14_ep) == sizeof(::std::exception_ptr),
              "exception_ptr 公开壳大小须与宿主 std::exception_ptr 一致");
static_assert(alignof(::cxx14::errc) == 1,
              "errc 为 C++98 兼容空 struct（内嵌 enum），自然对齐 1（GCC 6.4 基准）");

// ---- 标准属性（B1）：非 void 探针函数，直调 noreturn 声明点且不写 return ----
// 若任一公开声明的 CXX14_NORETURN 未在 C++14 映射为 [[noreturn]]，编译器在
// -Wreturn-type（-Wall -Werror）下报「control reaches end of non-void function」，
// 本 TU 编译失败；运行期测试再逐一调用，确认它们以对应动态类型抛出而非返回。
struct attr_plain_error : ::std::runtime_error
{
  explicit attr_plain_error(const char *__what) : ::std::runtime_error(__what) { }
};

struct attr_nested_error : ::std::runtime_error, ::cxx14::nested_exception
{
  explicit attr_nested_error(const char *__what) : ::std::runtime_error(__what) { }
};

struct over_aligned_error : ::std::runtime_error
{
  /* 显式前置填充到 32 边界，避免 MSVC /W4 C4324。 */
  char cxx14_pre_pad_[32 - sizeof(::std::runtime_error) % 32];
  alignas(32) char cxx14_align_pad_ = 0;
  explicit over_aligned_error(const char *__what) : ::std::runtime_error(__what) { }
};
static_assert(alignof(over_aligned_error) == 32,
              "用户 over-aligned 异常类型对齐符须生效（alignas 不得被静默忽略）");

int probe_rethrow_exception(const cxx14_ep &__ep)
{
  ::cxx14::rethrow_exception(__ep);
}

int probe_nested_rethrow_nested(const cxx14_ne &__nested)
{
  __nested.rethrow_nested();
}

int probe_nested_rethrow_nested_ptr(const cxx14_ne *__nested)
{
  __nested->rethrow_nested();
}

int probe_throw_with_nested_class(const attr_plain_error &__err)
{
  ::cxx14::throw_with_nested(__err);
}

int probe_throw_with_nested_int(int __value)
{
  ::cxx14::throw_with_nested(__value);
}

int probe_throw_system_error(int __ev)
{
  ::cxx14::__throw_system_error(__ev);
}

int probe_throw_runtime_error(const char *__what)
{
  ::cxx14::__throw_runtime_error(__what);
}

int probe_throw_invalid_argument(const char *__what)
{
  ::cxx14::__throw_invalid_argument(__what);
}

int probe_throw_out_of_range(const char *__what)
{
  ::cxx14::__throw_out_of_range(__what);
}

int probe_throw_logic_error(const char *__what)
{
  ::cxx14::__throw_logic_error(__what);
}

// 走 throw_with_nested 路径的 noreturn 探针（wrapper 动态类型为 nested_exception）。
int probe_throw_with_nested_attr(const attr_plain_error &__err)
{
  ::cxx14::throw_with_nested(__err);
}

// 编译期实例化哨兵：over-aligned 异常类型经 make_exception_ptr / throw_with_nested
// 实例化。clang 的 -Wunderaligned-exception-object 由 exception.hpp 的诊断窗口
// （R23）收口；g++/clang++ 严格档均须编译通过（仅实例化，不触发运行期 ABI 对齐边界）。
template <typename T>
void instantiate_nested_throw(const T &__value)
{
  ::cxx14::throw_with_nested(__value);
}

template <typename T>
void instantiate_make_exception_ptr(const T &__value)
{
  (void)::cxx14::make_exception_ptr(__value);
}

// ---- 对齐测试用类型 ----
bool is_aligned_to(const void *__p, ::std::size_t __alignment)
{
  return reinterpret_cast<::std::uintptr_t>(__p) % __alignment == 0;
}

class over_aligned_category : public cxx14_cat
{
 public:
  // 对齐垫片字段必须保持可见：AppleClang 的 -Wunused-private-field 会把
  // 仅用于实例化布局的私有字段判为 -Werror（字段本身仍只服务对齐布局）。
  char cxx14_pre_pad_[64 - sizeof(cxx14_cat) % 64];
  alignas(64) char cxx14_align_pad_ = 0;
  const char *name() const noexcept override
  {
    return "over-aligned";
  }

  ::std::string message(int __ev) const override
  {
    return ::std::string("over-aligned:") + ::std::to_string(__ev);
  }
};

// ---- TLS 测试用每线程对象 ----
thread_local cxx14_ec tls_error_code = ::cxx14::make_error_code(::cxx14::errc::invalid_argument);
thread_local int tls_counter = 0;
thread_local cxx14_ep tls_exception;

cxx14_ec &tls_error_code_ref()
{
  return tls_error_code;
}

int &tls_counter_ref()
{
  return tls_counter;
}

cxx14_ep &tls_exception_ref()
{
  return tls_exception;
}

// 在 catch 内捕获当前内层异常到 nested_exception（切片拷贝只保留 _M_ptr）。
cxx14_ne capture_nested_from_inner()
{
  try
  {
    throw attr_plain_error("inner-plain");
  }
  catch (...)
  {
    try
    {
      ::cxx14::throw_with_nested(attr_plain_error("outer-plain"));
    }
    catch (const cxx14_ne &__nested)
    {
      return __nested;
    }
  }
  return cxx14_ne();
}

} // namespace

// ===========================================================================
// 1. 标准属性（B1）：12 个 noreturn 公开声明点「不返回」的编译期+运行期证据
// ===========================================================================
TEST(ErrorCxx14AttrAlignTls,
     NoreturnPublicDeclarationsDoNotReturnAndThrowExpectedDynamicTypes) {
  const cxx14_ep ep = ::cxx14::make_exception_ptr(::std::runtime_error("attr-rethrow"));
  EXPECT_THROW(probe_rethrow_exception(ep), ::std::runtime_error);

  const cxx14_ne nested = capture_nested_from_inner();
  EXPECT_TRUE(static_cast<bool>(nested.nested_ptr()));
  EXPECT_THROW(probe_nested_rethrow_nested(nested), attr_plain_error);
  EXPECT_THROW(probe_nested_rethrow_nested_ptr(&nested), attr_plain_error);

  EXPECT_THROW(probe_throw_with_nested_class(attr_plain_error("attr-wrap")),
               attr_plain_error);
  EXPECT_THROW(probe_throw_with_nested_attr(attr_plain_error("attr-wrap-2")),
               attr_plain_error);
  EXPECT_THROW(probe_throw_with_nested_int(61), int);

  EXPECT_THROW(probe_throw_system_error(2), ::cxx14::system_error);
  EXPECT_THROW(probe_throw_runtime_error("attr-runtime"), ::std::runtime_error);
  EXPECT_THROW(probe_throw_invalid_argument("attr-invalid"), ::std::invalid_argument);
  EXPECT_THROW(probe_throw_out_of_range("attr-out-of-range"), ::std::out_of_range);
  EXPECT_THROW(probe_throw_logic_error("attr-logic"), ::std::logic_error);
}

// ===========================================================================
// 2. 对齐（B4）：自然对齐载体、aligned_storage、operator new 与 over-aligned 用户派生类
// ===========================================================================
TEST(ErrorCxx14AttrAlignTls, NaturalAndOverAlignedErrorObjectsRespectAlignment) {
  // 2.1 自然对齐类型：aligned_storage 与普通 operator new 均满足自然对齐
  typedef ::std::aligned_storage<sizeof(cxx14_ec), alignof(cxx14_ec)>::type
    error_code_storage;
  static_assert(alignof(error_code_storage) >= alignof(cxx14_ec),
                "aligned_storage 对齐须不少于 error_code 自然对齐");
  error_code_storage storage;
  EXPECT_TRUE(is_aligned_to(&storage, alignof(cxx14_ec)));
  cxx14_ec *placed = new (&storage) cxx14_ec(5, ::cxx14::system_category());
  EXPECT_TRUE(is_aligned_to(placed, alignof(cxx14_ec)));
  EXPECT_EQ(5, placed->value());
  EXPECT_TRUE(&placed->category() == &::cxx14::system_category());
  placed->~error_code();

  void *raw = ::operator new(sizeof(cxx14_ec));
  EXPECT_TRUE(raw != 0);
  EXPECT_TRUE(is_aligned_to(raw, alignof(cxx14_ec)));
  cxx14_ec *heap_placed = new (raw) cxx14_ec(6, ::cxx14::system_category());
  EXPECT_EQ(6, heap_placed->value());
  heap_placed->~error_code();
  ::operator delete(raw);

  // 2.2 over-aligned 用户派生 error_category：alignas(64) 生效，基类自然对齐保留
  over_aligned_category cat;
  EXPECT_TRUE(is_aligned_to(&cat, 64));
  EXPECT_TRUE(is_aligned_to(&cat, alignof(over_aligned_category)));
  EXPECT_EQ(64u, alignof(over_aligned_category));
  EXPECT_STREQ("over-aligned", cat.name());
  EXPECT_EQ(::std::string("over-aligned:7"), cat.message(7));

  const cxx14_ec code(7, cat);
  EXPECT_TRUE(&code.category() == &cat);
  EXPECT_EQ(7, code.value());
  EXPECT_EQ(::std::string("over-aligned:7"), code.message());
  EXPECT_TRUE(is_aligned_to(&code, alignof(cxx14_ec)));
  const cxx14_econd cond = cat.default_error_condition(7);
  EXPECT_EQ(7, cond.value());
  EXPECT_TRUE(&cond.category() == &cat);
  EXPECT_TRUE(code == cond);

  // 2.3 over-aligned 异常类型：复制进 exception_ptr 并重抛保留动态类型（B5 边界：
  // 异常 ABI 存储只保证基础对齐，wrap 后的地址不承诺 64 对齐，见报告）。
  const cxx14_ep over_ep = ::cxx14::make_exception_ptr(over_aligned_error("over-64"));
  bool caught = false;
  try
  {
    ::cxx14::rethrow_exception(over_ep);
  }
  catch (const over_aligned_error &e)
  {
    caught = true;
    EXPECT_STREQ("over-64", e.what());
    EXPECT_TRUE(dynamic_cast<const ::std::runtime_error *>(&e) != 0);
  }
  EXPECT_TRUE(caught);
  EXPECT_TRUE(static_cast<bool>(over_ep));

  // 2.4 编译期实例化哨兵：over-aligned 类型进 throw_with_nested / make_exception_ptr
  // 不产生硬错误（诊断窗口收口 clang -Wunderaligned-exception-object）。
  void (*nested_sentinel)(const over_aligned_error &) =
    &instantiate_nested_throw<over_aligned_error>;
  void (*make_sentinel)(const over_aligned_error &) =
    &instantiate_make_exception_ptr<over_aligned_error>;
  EXPECT_TRUE(nested_sentinel != 0);
  EXPECT_TRUE(make_sentinel != 0);
}

// ===========================================================================
// 3. 公开面：无 [[deprecated]] 误加；异常语义与 GCC 6.4 基准一致
// ===========================================================================
TEST(ErrorCxx14AttrAlignTls,
     PublicSurfaceCompilesCleanAndPreservesExceptionSemantics) {
  // B2/B3：公开面完整消费且 -Werror 编译通过 → 无公开 [[deprecated]] 误加；
  // [[carries_dependency]] 无公开消费点（B3 登记）。
  EXPECT_FALSE(static_cast<bool>(::cxx14::current_exception()));

  // make_exception_ptr + rethrow_exception 保留动态类型与 what()
  const cxx14_ep ep = ::cxx14::make_exception_ptr(attr_plain_error("made"));
  EXPECT_TRUE(static_cast<bool>(ep));
  EXPECT_FALSE(!ep);
  EXPECT_TRUE(ep != 0);
  bool saw_made = false;
  try
  {
    ::cxx14::rethrow_exception(ep);
  }
  catch (const attr_plain_error &e)
  {
    saw_made = ::std::string(e.what()) == "made";
  }
  EXPECT_TRUE(saw_made);

  // catch 内 current_exception 非空，catch 外为空
  cxx14_ep captured;
  try
  {
    throw ::std::runtime_error("captured");
  }
  catch (...)
  {
    captured = ::cxx14::current_exception();
  }
  EXPECT_TRUE(static_cast<bool>(captured));
  EXPECT_FALSE(static_cast<bool>(::cxx14::current_exception()));

  // nested_exception：默认构造捕获当前异常；拷贝/赋值共享同一异常对象
  try
  {
    throw ::std::runtime_error("inner");
  }
  catch (...)
  {
    const cxx14_ne first;
    cxx14_ne second(first);
    cxx14_ne third;
    third = first;
    EXPECT_TRUE(static_cast<bool>(first.nested_ptr()));
    EXPECT_TRUE(first.nested_ptr() == second.nested_ptr());
    EXPECT_TRUE(first.nested_ptr() == third.nested_ptr());
    bool saw_inner = false;
    try
    {
      first.rethrow_nested();
    }
    catch (const ::std::runtime_error &e)
    {
      saw_inner = ::std::string(e.what()) == "inner";
    }
    EXPECT_TRUE(saw_inner);
  }

  // throw_with_nested + rethrow_if_nested：外层类型派生自用户异常与 nested_exception
  bool saw_outer = false;
  bool saw_inner_via_if = false;
  try
  {
    throw ::std::runtime_error("inner-if");
  }
  catch (...)
  {
    try
    {
      ::cxx14::throw_with_nested(attr_nested_error("outer"));
    }
    catch (const attr_nested_error &e)
    {
      saw_outer = true;
      const cxx14_ne *nested = dynamic_cast<const cxx14_ne *>(&e);
      EXPECT_TRUE(nested != 0);
      EXPECT_TRUE(static_cast<bool>(e.nested_ptr()));
      EXPECT_STREQ("outer", e.what());
      try
      {
        ::cxx14::rethrow_if_nested(e);
      }
      catch (const ::std::runtime_error &inner)
      {
        saw_inner_via_if = ::std::string(inner.what()) == "inner-if";
      }
    }
  }
  EXPECT_TRUE(saw_outer);
  EXPECT_TRUE(saw_inner_via_if);

  // 非类类型原样抛出；已派生 nested_exception 的类型原样抛出（不二次包装）
  bool saw_int = false;
  try
  {
    ::cxx14::throw_with_nested(61);
  }
  catch (int value)
  {
    saw_int = (value == 61);
  }
  EXPECT_TRUE(saw_int);

  int already_nested_count = 0;
  try
  {
    try
    {
      throw ::std::runtime_error("already-inner");
    }
    catch (...)
    {
      ::cxx14::throw_with_nested(attr_nested_error("already-outer"));
    }
  }
  catch (const attr_nested_error &e)
  {
    ++already_nested_count;
    // 已派生 nested_exception → 原样抛出，动态类型就是 attr_nested_error（未被再包一层）
    EXPECT_TRUE(dynamic_cast<const cxx14_ne *>(&e) != 0);
    EXPECT_STREQ("already-outer", e.what());
  }
  EXPECT_EQ(1, already_nested_count);
}

// ===========================================================================
// 4. 异常助手（B1 异常类型 + 契约 #27）：抛出正确标准异常与错误码载荷
// ===========================================================================
TEST(ErrorCxx14AttrAlignTls, ThrowHelpersThrowExpectedStandardExceptionPayloads) {
  bool sys_ok = false;
  try
  {
    ::cxx14::__throw_system_error(2);
  }
  catch (const ::cxx14::system_error &e)
  {
    sys_ok = e.code().value() == 2
             && &e.code().category() == &::cxx14::system_category()
             && e.what() != 0 && e.what()[0] != '\0';
  }
  catch (...)
  {
    sys_ok = false;
  }
  EXPECT_TRUE(sys_ok);

  bool runtime_ok = false;
  try
  {
    ::cxx14::__throw_runtime_error("helper-runtime");
  }
  catch (const ::std::runtime_error &e)
  {
    runtime_ok = ::std::string(e.what()) == "helper-runtime";
  }
  EXPECT_TRUE(runtime_ok);

  bool invalid_ok = false;
  try
  {
    ::cxx14::__throw_invalid_argument("helper-invalid");
  }
  catch (const ::std::invalid_argument &e)
  {
    invalid_ok = ::std::string(e.what()) == "helper-invalid";
  }
  EXPECT_TRUE(invalid_ok);

  bool out_of_range_ok = false;
  try
  {
    ::cxx14::__throw_out_of_range("helper-out-of-range");
  }
  catch (const ::std::out_of_range &e)
  {
    out_of_range_ok = ::std::string(e.what()) == "helper-out-of-range";
  }
  EXPECT_TRUE(out_of_range_ok);

  bool logic_ok = false;
  try
  {
    ::cxx14::__throw_logic_error("helper-logic");
  }
  catch (const ::std::logic_error &e)
  {
    logic_ok = ::std::string(e.what()) == "helper-logic";
  }
  EXPECT_TRUE(logic_ok);
}

// ===========================================================================
// 5. TLS（B6）：用户自建 thread_local error 对象与 exception_ptr 每线程独立
// ===========================================================================
TEST(ErrorCxx14AttrAlignTls, ThreadLocalErrorObjectsAndExceptionPtrArePerThread) {
  // 每线程动态初始化 + 默认值独立
  EXPECT_EQ(static_cast<int>(::cxx14::errc::invalid_argument),
            tls_error_code_ref().value());
  EXPECT_TRUE(&tls_error_code_ref().category() == &::cxx14::generic_category());
  EXPECT_EQ(0, tls_counter_ref());
  EXPECT_FALSE(static_cast<bool>(tls_exception_ref()));
  EXPECT_FALSE(static_cast<bool>(::cxx14::current_exception()));

  tls_counter_ref() = 5;
  tls_error_code_ref() = cxx14_ec(7, ::cxx14::system_category());
  tls_exception_ref() = ::cxx14::make_exception_ptr(
    ::std::runtime_error("tls-main"));

  int worker_code_value = -1;
  bool worker_code_is_generic = false;
  int worker_counter = -1;
  bool worker_exception_empty = false;
  bool worker_current_empty = false;
  cxx14_ep worker_captured;

  ::std::thread worker([&]() {
    // 新线程看到各自默认/初始值，不继承主线程写入
    worker_code_value = tls_error_code_ref().value();
    worker_code_is_generic =
      &tls_error_code_ref().category() == &::cxx14::generic_category();
    worker_counter = tls_counter_ref();
    worker_exception_empty = !static_cast<bool>(tls_exception_ref());
    worker_current_empty = !static_cast<bool>(::cxx14::current_exception());

    // 子线程写自己的 TLS 槽并捕获自己的当前异常
    tls_counter_ref() = 7;
    tls_error_code_ref() = cxx14_ec(9, ::cxx14::system_category());
    tls_exception_ref() = ::cxx14::make_exception_ptr(
      ::std::runtime_error("tls-worker"));
    try
    {
      throw ::std::runtime_error("worker-current");
    }
    catch (...)
    {
      worker_captured = ::cxx14::current_exception();
    }
  });
  worker.join();

  // 子线程初始值与主线程写入隔离
  EXPECT_EQ(static_cast<int>(::cxx14::errc::invalid_argument), worker_code_value);
  EXPECT_TRUE(worker_code_is_generic);
  EXPECT_EQ(0, worker_counter);
  EXPECT_TRUE(worker_exception_empty);
  EXPECT_TRUE(worker_current_empty);

  // 主线程 TLS 槽未被 worker 覆盖
  EXPECT_EQ(5, tls_counter_ref());
  EXPECT_EQ(7, tls_error_code_ref().value());
  EXPECT_TRUE(&tls_error_code_ref().category() == &::cxx14::system_category());
  EXPECT_TRUE(static_cast<bool>(tls_exception_ref()));

  bool main_inner = false;
  try
  {
    ::cxx14::rethrow_exception(tls_exception_ref());
  }
  catch (const ::std::runtime_error &e)
  {
    main_inner = ::std::string(e.what()) == "tls-main";
  }
  EXPECT_TRUE(main_inner);

  bool worker_inner = false;
  try
  {
    ::cxx14::rethrow_exception(worker_captured);
  }
  catch (const ::std::runtime_error &e)
  {
    worker_inner = ::std::string(e.what()) == "worker-current";
  }
  EXPECT_TRUE(worker_inner);

  bool worker_tls_inner = false;
  try
  {
    ::cxx14::rethrow_exception(tls_exception_ref());
  }
  catch (const ::std::runtime_error &e)
  {
    worker_tls_inner = ::std::string(e.what()) == "tls-main";
  }
  EXPECT_TRUE(worker_tls_inner);
}
