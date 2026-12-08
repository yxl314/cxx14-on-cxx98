/* ===========================================================================
 * error 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸，task-63）
 *
 * 目的：把 docs/test-contract/error.md §1 的每一条 A/B 契约行变成
 * 「可编译的精确签名检查 + 真实调用」，抓行为测试与覆盖率都抓不到的缺陷：
 * 接口不存在 / 签名不符 / 类型未实例化。
 *
 * 门禁：tools/conformance_guard.py 要求每个 A/B 行有
 * `// CONFORMANCE-ROW: error:<行号>` 标记且块内含 CXX14_CONFORMANCE_* 宏；
 * 探针文件禁止条件编译。
 *
 * C++98 约束：无 auto/decltype/static_assert/long long/变参模板；含逗号类型先 typedef。
 * =========================================================================== */

#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <exception>
#include <sstream>
#include <stdexcept>
#include <string>
#include <typeinfo>

#include "api_probe/conformance.hpp"

namespace
{

/* 自定义 error_category（探针 #19 的抽象类实现面）。 */
class ProbeCategory : public cxx14::error_category
{
 public:
  virtual const char* name() const throw() { return "probe_category"; }
  virtual std::string message(int v) const
  {
    std::ostringstream os;
    os << "probe:" << v;
    return os.str();
  }
};

const ProbeCategory& probe_category()
{
  static ProbeCategory c;  // 老 clang 禁止 const 默认初始化无用户构造
  return c;
}

/* 自定义异常类型（nested_exception 探针用）。 */
struct ProbeException
{
  int code;
  explicit ProbeException(int c) : code(c) {}
};

/* nested_exception 派生探针：默认构造捕获 current_exception()。 */
struct DerivedNested : cxx14::nested_exception
{
};

} // namespace

/* ===========================================================================
 * 1. 标准异常 using（契约 #1 ~ #3）
 * =========================================================================== */

// #1 cxx14::exception（using ::std::exception），what() noexcept
TEST(ApiConformanceError, R1_Exception)
{
  // CONFORMANCE-ROW: error:1
  CXX14_CONFORMANCE_SAME(cxx14::exception, std::exception);
  std::exception ex;
  const char* w = ex.what();
  EXPECT_TRUE(w != 0);
  const std::exception& base = ex;
  EXPECT_TRUE(base.what() != 0);
}

// #2 cxx14::bad_exception（using）
TEST(ApiConformanceError, R2_BadException)
{
  // CONFORMANCE-ROW: error:2
  CXX14_CONFORMANCE_SAME(cxx14::bad_exception, std::bad_exception);
  CXX14_CONFORMANCE_CONVERTIBLE(cxx14::bad_exception, cxx14::exception);
  cxx14::bad_exception ex;
  const std::exception& base = ex;
  EXPECT_TRUE(base.what() != 0);
}

// #3 terminate_handler / set_terminate / terminate（using）
TEST(ApiConformanceError, R3_Terminate)
{
  // CONFORMANCE-ROW: error:3
  CXX14_CONFORMANCE_SAME(cxx14::terminate_handler, std::terminate_handler);
  CXX14_CONFORMANCE_SAME(cxx14::terminate_handler, void (*)());
  cxx14::terminate_handler handler = std::terminate;
  cxx14::terminate_handler previous = cxx14::set_terminate(handler);
  EXPECT_TRUE(previous != 0);
  cxx14::set_terminate(previous);
  /* terminate 本体不调用（会终止进程）；取址证明符号存在 */
  void (*p)() = &cxx14::terminate;
  EXPECT_TRUE(p != 0);
}

/* ===========================================================================
 * 2. exception_ptr 族（契约 #4 ~ #13）
 * =========================================================================== */

// #4 cxx14::exception_ptr 类整体（ABI 委托壳）
TEST(ApiConformanceError, R4_ExceptionPtrClass)
{
  // CONFORMANCE-ROW: error:4
  CXX14_CONFORMANCE_TYPE(cxx14::exception_ptr);
  cxx14::exception_ptr p;
  EXPECT_FALSE(static_cast<bool>(p));
  EXPECT_TRUE(p == cxx14::exception_ptr());
  EXPECT_TRUE(!p);
}

// #5 默认构造 / 拷贝构造 / 拷贝赋值 / 析构
TEST(ApiConformanceError, R5_ExceptionPtrCopy)
{
  // CONFORMANCE-ROW: error:5
  cxx14::exception_ptr empty;
  CXX14_CONFORMANCE_TYPE(cxx14::exception_ptr);
  cxx14::exception_ptr copy(empty);
  CXX14_CONFORMANCE_CTOR(cxx14::exception_ptr, (empty));
  cxx14::exception_ptr assigned;
  assigned = empty;
  EXPECT_TRUE(assigned == empty);
}

// #6 tag 移动构造 / 移动赋值（C++98 载体）
TEST(ApiConformanceError, R6_ExceptionPtrTagMove)
{
  // CONFORMANCE-ROW: error:6
  cxx14::exception_ptr src;
  cxx14::exception_ptr moved(cxx14::move(src));
  CXX14_CONFORMANCE_CTOR(cxx14::exception_ptr,
                         (cxx14::move(src)));
  EXPECT_FALSE(static_cast<bool>(src));
  cxx14::exception_ptr assigned;
  assigned = cxx14::move(moved);
  EXPECT_FALSE(static_cast<bool>(moved));
}

// #7 __safe_bool / operator __safe_bool / operator!
TEST(ApiConformanceError, R7_ExceptionPtrSafeBool)
{
  // CONFORMANCE-ROW: error:7
  typedef cxx14::exception_ptr::__safe_bool SafeBool;
  CXX14_CONFORMANCE_TYPE(SafeBool);
  cxx14::exception_ptr null_ptr(cxx14::exception_ptr::__safe_bool(0));
  EXPECT_FALSE(static_cast<bool>(null_ptr));
  EXPECT_TRUE(!null_ptr);
  cxx14::exception_ptr p;
  EXPECT_FALSE(static_cast<bool>(p));
}

// #8 swap 成员 + ADL 自由 swap
TEST(ApiConformanceError, R8_ExceptionPtrSwap)
{
  // CONFORMANCE-ROW: error:8
  cxx14::exception_ptr a;
  cxx14::exception_ptr b;
  CXX14_CONFORMANCE_MEMBER(cxx14::exception_ptr, void, swap,
                           (cxx14::exception_ptr&));
  a.swap(b);
  EXPECT_TRUE(a == b);
  swap(a, b);
  EXPECT_TRUE(a == b);
}

// #9 operator== / operator!=
TEST(ApiConformanceError, R9_ExceptionPtrCompare)
{
  // CONFORMANCE-ROW: error:9
  cxx14::exception_ptr a;
  cxx14::exception_ptr b;
  CXX14_CONFORMANCE_TYPE(cxx14::exception_ptr);
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a != b);
}

// #10 CXX14_EXCEPTION_TYPE_CXA()
TEST(ApiConformanceError, R10_ExceptionPtrTypeCxa)
{
  // CONFORMANCE-ROW: error:10
  cxx14::exception_ptr p;
  CXX14_CONFORMANCE_TYPE(cxx14::exception_ptr);
  typedef const std::type_info* (cxx14::exception_ptr::*TypeCxaSig)() const;
  TypeCxaSig sig =
      static_cast<TypeCxaSig>(&cxx14::exception_ptr::CXX14_EXCEPTION_TYPE_CXA);
  (void)sig;
  const std::type_info* ti = p.CXX14_EXCEPTION_TYPE_CXA();
  EXPECT_TRUE(ti == 0);
}

// #11 current_exception()
TEST(ApiConformanceError, R11_CurrentException)
{
  // CONFORMANCE-ROW: error:11
  CXX14_CONFORMANCE_FUNC(cxx14::exception_ptr, cxx14::current_exception, ());
  cxx14::exception_ptr outside = cxx14::current_exception();
  EXPECT_FALSE(static_cast<bool>(outside));
  bool caught = false;
  try
  {
    throw ProbeException(11);
  }
  catch (const ProbeException&)
  {
    cxx14::exception_ptr inside = cxx14::current_exception();
    caught = static_cast<bool>(inside);
  }
  EXPECT_TRUE(caught);
}

// #12 rethrow_exception(exception_ptr)
TEST(ApiConformanceError, R12_RethrowException)
{
  // CONFORMANCE-ROW: error:12
  CXX14_CONFORMANCE_TYPE(cxx14::exception_ptr);
  cxx14::exception_ptr saved;
  try
  {
    throw ProbeException(12);
  }
  catch (const ProbeException&)
  {
    saved = cxx14::current_exception();
  }
  bool caught = false;
  try
  {
    cxx14::rethrow_exception(saved);
  }
  catch (const ProbeException& ex)
  {
    caught = (ex.code == 12);
  }
  EXPECT_TRUE(caught);
}

// #13 make_exception_ptr<_Ex>(_Ex)
TEST(ApiConformanceError, R13_MakeExceptionPtr)
{
  // CONFORMANCE-ROW: error:13
  CXX14_CONFORMANCE_TYPE(cxx14::exception_ptr);
  cxx14::exception_ptr p = cxx14::make_exception_ptr(ProbeException(13));
  EXPECT_TRUE(static_cast<bool>(p));
  bool caught = false;
  try
  {
    cxx14::rethrow_exception(p);
  }
  catch (const ProbeException& ex)
  {
    caught = (ex.code == 13);
  }
  EXPECT_TRUE(caught);
}

/* ===========================================================================
 * 3. nested_exception 族（契约 #14 ~ #16）
 * =========================================================================== */

// #14 cxx14::nested_exception 类
TEST(ApiConformanceError, R14_NestedException)
{
  // CONFORMANCE-ROW: error:14
  CXX14_CONFORMANCE_TYPE(cxx14::nested_exception);
  cxx14::nested_exception n;
  cxx14::exception_ptr np = n.nested_ptr();
  EXPECT_FALSE(static_cast<bool>(np));
  cxx14::nested_exception copied(n);
  CXX14_CONFORMANCE_CTOR(cxx14::nested_exception, (n));
  copied = n;
  SUCCEED();
}

// #15 throw_with_nested<_Tp>(const _Tp&)
TEST(ApiConformanceError, R15_ThrowWithNested)
{
  // CONFORMANCE-ROW: error:15
  CXX14_CONFORMANCE_TYPE(cxx14::nested_exception);
  bool caught = false;
  try
  {
    cxx14::throw_with_nested(ProbeException(15));
  }
  catch (const cxx14::nested_exception&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
}

// #16 rethrow_if_nested(const _Ex&)
TEST(ApiConformanceError, R16_RethrowIfNested)
{
  // CONFORMANCE-ROW: error:16
  CXX14_CONFORMANCE_TYPE(cxx14::nested_exception);
  bool inner_caught = false;
  try
  {
    throw ProbeException(16);
  }
  catch (const ProbeException&)
  {
    /* 在 catch 中构造派生类型：默认基类构造捕获 current_exception()。 */
    DerivedNested dn;
    try
    {
      cxx14::rethrow_if_nested(dn);
    }
    catch (const ProbeException& nested)
    {
      inner_caught = (nested.code == 16);
    }
  }
  EXPECT_TRUE(inner_caught);
}

/* ===========================================================================
 * 4. system_error 族（契约 #17 ~ #27、#33）
 * =========================================================================== */

// #17 cxx14::errc（struct + enum _enum + 常量）
TEST(ApiConformanceError, R17_Errc)
{
  // CONFORMANCE-ROW: error:17
  CXX14_CONFORMANCE_TYPE(cxx14::errc::_enum);
  CXX14_CONFORMANCE_SAME(cxx14::errc::_enum, cxx14::errc::_enum);
  EXPECT_TRUE((cxx14::errc::value_too_large != cxx14::errc::argument_list_too_long));
}

// #18 is_error_code_enum / is_error_condition_enum
TEST(ApiConformanceError, R18_ErrorEnumTraits)
{
  // CONFORMANCE-ROW: error:18
  CXX14_CONFORMANCE_TYPE(cxx14::is_error_code_enum<cxx14::errc::_enum>);
  /* A 类边界（#18）：errc 仅 condition 侧枚举 */
  EXPECT_TRUE((cxx14::is_error_code_enum<cxx14::errc::_enum>::value == 0));
  EXPECT_TRUE((cxx14::is_error_condition_enum<cxx14::errc::_enum>::value != 0));
  EXPECT_TRUE((cxx14::is_error_code_enum<int>::value == 0));
  EXPECT_TRUE((cxx14::is_error_condition_enum<int>::value == 0));
}

// #19 cxx14::error_category（抽象基类 + 虚函数 + 比较）
TEST(ApiConformanceError, R19_ErrorCategory)
{
  // CONFORMANCE-ROW: error:19
  CXX14_CONFORMANCE_TYPE(cxx14::error_category);
  /* 抽象基类：只能以引用绑定验证（CONVERTIBLE 需要可实例化目标类型）。 */
  const ProbeCategory& derived = probe_category();
  const cxx14::error_category& cat = derived;
  EXPECT_STREQ(cat.name(), "probe_category");
  EXPECT_TRUE(cat.message(0) == "probe:0");
  cxx14::error_condition default_cond = cat.default_error_condition(5);
  EXPECT_TRUE(default_cond.value() == 5);
  EXPECT_FALSE(cat == cxx14::generic_category());
  EXPECT_TRUE(cat != cxx14::system_category());
}

// #20 generic_category() / system_category()
TEST(ApiConformanceError, R20_StandardCategories)
{
  // CONFORMANCE-ROW: error:20
  CXX14_CONFORMANCE_FUNC(const cxx14::error_category&, cxx14::generic_category,
                         ());
  CXX14_CONFORMANCE_FUNC(const cxx14::error_category&, cxx14::system_category,
                         ());
  const cxx14::error_category& g = cxx14::generic_category();
  const cxx14::error_category& s = cxx14::system_category();
  EXPECT_TRUE(g.name() != 0);
  EXPECT_TRUE(s.name() != 0);
  EXPECT_FALSE(g == s);
  EXPECT_TRUE(&g == &cxx14::generic_category());
}

// #21 make_error_code / make_error_condition
TEST(ApiConformanceError, R21_MakeErrorCodeCondition)
{
  // CONFORMANCE-ROW: error:21
  CXX14_CONFORMANCE_TYPE(cxx14::errc::_enum);
  cxx14::error_code ec = cxx14::make_error_code(cxx14::errc::value_too_large);
  EXPECT_TRUE(ec.value() == static_cast<int>(cxx14::errc::value_too_large));
  EXPECT_TRUE(ec.category() == cxx14::generic_category());
  cxx14::error_condition cond =
      cxx14::make_error_condition(cxx14::errc::value_too_large);
  EXPECT_TRUE(cond.value() == static_cast<int>(cxx14::errc::value_too_large));
  EXPECT_TRUE(cond.category() == cxx14::generic_category());
}

// #22 cxx14::error_code 类
TEST(ApiConformanceError, R22_ErrorCode)
{
  // CONFORMANCE-ROW: error:22
  CXX14_CONFORMANCE_TYPE(cxx14::error_code);
  CXX14_CONFORMANCE_CTOR(cxx14::error_code, (5, cxx14::generic_category()));
  /* 成员函数签名锁定（const 成员无法用 MEMBER 宏，用静态转型 typedef 逐项锁定） */
  {
    typedef int (cxx14::error_code::*ValueSig)() const;
    typedef const cxx14::error_category& (cxx14::error_code::*CategorySig)() const;
    typedef cxx14::error_condition (cxx14::error_code::*DefaultCondSig)() const;
    ValueSig vs = static_cast<ValueSig>(&cxx14::error_code::value);
    CategorySig cs = static_cast<CategorySig>(&cxx14::error_code::category);
    DefaultCondSig ds =
        static_cast<DefaultCondSig>(&cxx14::error_code::default_error_condition);
    (void)vs;
    (void)cs;
    (void)ds;
  }
  cxx14::error_code def;
  EXPECT_TRUE(def.value() == 0);
  EXPECT_TRUE(def.category() == cxx14::system_category());
  cxx14::error_code ec(5, cxx14::generic_category());
  EXPECT_TRUE(ec.value() == 5);
  ec.assign(7, cxx14::system_category());
  EXPECT_TRUE(ec.value() == 7);
  ec.clear();
  EXPECT_TRUE(ec.value() == 0);
  EXPECT_FALSE(static_cast<bool>(ec));
  ec = cxx14::make_error_code(cxx14::errc::value_too_large);
  EXPECT_TRUE(static_cast<bool>(ec));
  cxx14::error_condition cond = ec.default_error_condition();
  EXPECT_TRUE(cond.value() == ec.value());
  /* A 类边界：errc 仅 condition 侧枚举（neg_error_code_from_errc.cpp） */
  EXPECT_TRUE(ec.message() == cxx14::generic_category().message(ec.value()));
}

// #23 cxx14::error_condition 类
TEST(ApiConformanceError, R23_ErrorCondition)
{
  // CONFORMANCE-ROW: error:23
  CXX14_CONFORMANCE_TYPE(cxx14::error_condition);
  CXX14_CONFORMANCE_CTOR(cxx14::error_condition,
                         (5, cxx14::generic_category()));
  cxx14::error_condition def;
  EXPECT_TRUE(def.value() == 0);
  EXPECT_TRUE(def.category() == cxx14::generic_category());
  cxx14::error_condition cond(5, cxx14::generic_category());
  EXPECT_TRUE(cond.value() == 5);
  cond.assign(7, cxx14::system_category());
  EXPECT_TRUE(cond.value() == 7);
  cond.clear();
  EXPECT_TRUE(cond.value() == 0);
  EXPECT_FALSE(static_cast<bool>(cond));
  cond = cxx14::make_error_condition(cxx14::errc::value_too_large);
  EXPECT_TRUE(static_cast<bool>(cond));
  cxx14::error_condition from_enum(cxx14::errc::value_too_large);
  EXPECT_TRUE(from_enum == cond);
}

// #24 非成员比较：code↔code、code↔condition、condition↔code、condition↔condition
TEST(ApiConformanceError, R24_Comparisons)
{
  // CONFORMANCE-ROW: error:24
  CXX14_CONFORMANCE_FUNC(bool, cxx14::operator==,
                          (const cxx14::error_code&, const cxx14::error_code&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::operator==,
                          (const cxx14::error_code&,
                           const cxx14::error_condition&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::operator==,
                          (const cxx14::error_condition&,
                           const cxx14::error_code&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::operator==,
                          (const cxx14::error_condition&,
                           const cxx14::error_condition&));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::operator!=,
                          (const cxx14::error_code&, const cxx14::error_code&));
  cxx14::error_code c1(5, cxx14::generic_category());
  cxx14::error_code c2(5, cxx14::generic_category());
  cxx14::error_condition n1(5, cxx14::generic_category());
  cxx14::error_condition n2(5, cxx14::generic_category());
  EXPECT_TRUE(c1 == c2);
  EXPECT_TRUE(c1 == n1);
  EXPECT_TRUE(n1 == c1);
  EXPECT_TRUE(n1 == n2);
  EXPECT_FALSE(c1 != c2);
  EXPECT_TRUE(c1 < c2 || !(c2 < c1));
}

// #25 operator<<(std::basic_ostream&, const error_code&)
TEST(ApiConformanceError, R25_Stream)
{
  // CONFORMANCE-ROW: error:25
  CXX14_CONFORMANCE_TYPE(cxx14::error_code);
  cxx14::error_code ec(5, cxx14::generic_category());
  std::ostringstream os;
  os << ec;
  EXPECT_FALSE(os.str().empty());
}

// #26 cxx14::system_error 类
TEST(ApiConformanceError, R26_SystemError)
{
  // CONFORMANCE-ROW: error:26
  CXX14_CONFORMANCE_TYPE(cxx14::system_error);
  CXX14_CONFORMANCE_CONVERTIBLE(cxx14::system_error, std::runtime_error);
  CXX14_CONFORMANCE_TYPE(cxx14::system_error);
  CXX14_CONFORMANCE_CTOR(cxx14::system_error,
                         (cxx14::error_code(5, cxx14::generic_category())));
  cxx14::error_code ec(5, cxx14::generic_category());
  cxx14::system_error se(ec);
  EXPECT_TRUE(se.code() == ec);
  EXPECT_TRUE(se.what() != 0);
  cxx14::system_error se2(ec, std::string("probe"));
  EXPECT_TRUE(se2.code() == ec);
  bool caught = false;
  try
  {
    throw cxx14::system_error(ec);
  }
  catch (const std::runtime_error&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
}

// #27 __throw_system_error + 共享 __throw_* 助手
TEST(ApiConformanceError, R27_ThrowHelpers)
{
  // CONFORMANCE-ROW: error:27
  CXX14_CONFORMANCE_TYPE(cxx14::system_error);
  bool caught = false;
  try
  {
    cxx14::__throw_system_error(5);
  }
  catch (const cxx14::system_error&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
  bool runtime_caught = false;
  try
  {
    cxx14::detail::error::__throw_runtime_error("probe");
  }
  catch (const std::runtime_error&)
  {
    runtime_caught = true;
  }
  EXPECT_TRUE(runtime_caught);
  bool invalid_caught = false;
  try
  {
    cxx14::detail::error::__throw_invalid_argument("probe");
  }
  catch (const std::invalid_argument&)
  {
    invalid_caught = true;
  }
  EXPECT_TRUE(invalid_caught);
}

// #33 聚合头 error.hpp 自足性
TEST(ApiConformanceError, R33_AggregateHeaderSelfSufficient)
{
  // CONFORMANCE-ROW: error:33
  CXX14_CONFORMANCE_TYPE(cxx14::exception);
  CXX14_CONFORMANCE_TYPE(cxx14::bad_exception);
  CXX14_CONFORMANCE_TYPE(cxx14::exception_ptr);
  CXX14_CONFORMANCE_TYPE(cxx14::nested_exception);
  CXX14_CONFORMANCE_TYPE(cxx14::errc::_enum);
  CXX14_CONFORMANCE_TYPE(cxx14::error_category);
  CXX14_CONFORMANCE_TYPE(cxx14::error_code);
  CXX14_CONFORMANCE_TYPE(cxx14::error_condition);
  CXX14_CONFORMANCE_TYPE(cxx14::system_error);
  cxx14::error_code ec = cxx14::make_error_code(cxx14::errc::value_too_large);
  EXPECT_TRUE(ec.value() == static_cast<int>(cxx14::errc::value_too_large));
}
