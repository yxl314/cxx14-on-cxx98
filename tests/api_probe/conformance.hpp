#ifndef CXX14_TESTS_API_PROBE_CONFORMANCE_HPP
#define CXX14_TESTS_API_PROBE_CONFORMANCE_HPP 1

// tests/api_probe/conformance.hpp —— 公开接口「签名级一致性探针」宏：用函数/成员指针
// 精确类型绑定在编译期锁定接口存在性、参数/返回类型、重载与常量性；不符即编译失败。
// 宏全部是 C++98 语法（存量平台含 gcc 4.4.7 / clang 3.4 / MSVC 2015），只能在函数体
// （TEST 体）内使用；本头不 include 任何 cxx14 头，探针 TU 自己包含被测模块聚合头。
namespace cxx14
{
namespace tests
{
namespace api_probe
{

// is_same 的编译期实现（不依赖被测库，探针必须独立于被测实现）。
template<class _A, class _B>
struct same_type
{
  enum { value = 0 };
};

template<class _A>
struct same_type<_A, _A>
{
  enum { value = 1 };
};

// 条件为假时数组维度为 -1，编译失败。
template<bool _Cond>
struct static_require;

template<>
struct static_require<true>
{
  typedef char type;
};

} // namespace api_probe
} // namespace tests
} // namespace cxx14

// 成员函数精确签名锁定：Ret (Class::*)(Args) 必须存在。
// 例：CXX14_CONFORMANCE_MEMBER(cxx14::vector<int>, cxx14::vector<int>::iterator,
//                              insert, (cxx14::vector<int>::const_iterator,
//                                       cxx14::vector<int>::size_type,
//                                       const int&));
#define CXX14_CONFORMANCE_MEMBER(Class, Ret, Member, Args) \
  do { \
    typedef Ret (Class::*cxx14_probe_sig_t) Args; \
    cxx14_probe_sig_t cxx14_probe_sig_v = \
        static_cast<cxx14_probe_sig_t>(&Class::Member); \
    (void)cxx14_probe_sig_v; \
  } while (0)

// 成员函数模板精确签名锁定：显式模板实参 TArgs（如 <int, int>）。
#define CXX14_CONFORMANCE_MEMBER_T(Class, Ret, Member, TArgs, Args) \
  do { \
    typedef Ret (Class::*cxx14_probe_sig_t) Args; \
    cxx14_probe_sig_t cxx14_probe_sig_v = \
        static_cast<cxx14_probe_sig_t>(&Class::Member TArgs); \
    (void)cxx14_probe_sig_v; \
  } while (0)

// 自由函数精确签名锁定：Ret (*)(Args) 必须存在。
// 例：CXX14_CONFORMANCE_FUNC(cxx14::size_t, cxx14::hash<cxx14::type_index>,
//                            ...) —— 自由函数用 &Fn 形式。
#define CXX14_CONFORMANCE_FUNC(Ret, Fn, Args) \
  do { \
    typedef Ret (*cxx14_probe_fn_t) Args; \
    cxx14_probe_fn_t cxx14_probe_fn_v = \
        static_cast<cxx14_probe_fn_t>(&Fn); \
    (void)cxx14_probe_fn_v; \
  } while (0)

// 自由函数模板精确签名锁定（显式模板实参）。
#define CXX14_CONFORMANCE_FUNC_T(Ret, Fn, TArgs, Args) \
  do { \
    typedef Ret (*cxx14_probe_fn_t) Args; \
    cxx14_probe_fn_t cxx14_probe_fn_v = \
        static_cast<cxx14_probe_fn_t>(&Fn TArgs); \
    (void)cxx14_probe_fn_v; \
  } while (0)


// 构造函数 / 隐式转换（构造函数无法取成员指针，用真实构造表达式锁定）：
//   CXX14_CONFORMANCE_CTOR(Class, (arg1, arg2))   —— 直接初始化
//   CXX14_CONFORMANCE_IMPLICIT(Class, value)      —— 拷贝初始化（锁非 explicit）
#define CXX14_CONFORMANCE_CTOR(Class, Args) \
  do { Class cxx14_probe_ctor_v Args; (void)cxx14_probe_ctor_v; } while (0)

#define CXX14_CONFORMANCE_IMPLICIT(Class, Value) \
  do { Class cxx14_probe_impl_v = (Value); (void)cxx14_probe_impl_v; } while (0)

// 类型/别名存在性 + 完整性：sizeof 强制实例化完整类型（类模板）。
#define CXX14_CONFORMANCE_TYPE(Type) \
  do { (void)sizeof(Type); } while (0)

// 别名等价性：A 与 B 必须是同一类型。
#define CXX14_CONFORMANCE_SAME(A, B) \
  do { \
    typedef ::cxx14::tests::api_probe::static_require< \
        ::cxx14::tests::api_probe::same_type<A, B>::value>::type cxx14_probe_same_t; \
    (void)sizeof(cxx14_probe_same_t); \
  } while (0)

// 可转换性/可构造性（例如 explicit 与否、隐式转换是否成立）。
// 用法：CXX14_CONFORMANCE_CONVERTIBLE(From, To) 要求 From 能隐式转换到 To。
#define CXX14_CONFORMANCE_CONVERTIBLE(From, To) \
  do { \
    To cxx14_probe_to = From(); \
    (void)cxx14_probe_to; \
  } while (0)

#endif // CXX14_TESTS_API_PROBE_CONFORMANCE_HPP
