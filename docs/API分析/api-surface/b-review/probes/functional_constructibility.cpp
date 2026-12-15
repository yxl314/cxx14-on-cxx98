// 1.0.8 B 收口（meta 组）functional `function` 模板构造/赋值 SFINAE 差分。
// 同一可调用体×签名矩阵（376 例）分别在 C++98 档 + cxx14 头与 C++14 档 + std 头
// 下输出 is_constructible/is_assignable 结果，由 run_semantic_diffs.sh 比较。
// 期望：0 差异（残余 cv/实参近似未观察到反例；分类仍按 SFINAE 近似保留 B）。
#ifdef REF
#include <functional>
#include <type_traits>
namespace ns = std;
#else
#include <cxx14/functional/functional.hpp>
namespace ns = cxx14;
#endif
#include <iostream>

struct Nullary { int operator()() const { return 1; } };
struct Unary { int operator()(int a) const { return a; } };
struct UnaryLongRet { long operator()(int a) const { return a; } };
struct UnaryVoidRet { void operator()(int a) const { (void)a; } };
struct UnaryRefArg { int operator()(int& a) const { return a; } };
struct UnaryConstRefArg { int operator()(const int& a) const { return a; } };
struct UnaryConstOnly { int operator()(int a) { return a; } };
struct NotCallable { };
struct NonCopyableUnary : private Unary { };
class PrivateCall { int operator()(int) const; };
struct AbstractCall { virtual int operator()(int) const = 0; };

struct FwdArg { };
struct NineArgs { int operator()(int,int,int,int,int,int,int,int,int) const { return 0; } };
struct EightArgs { int operator()(int,int,int,int,int,int,int,int) const { return 0; } };
struct TwoArgs { int operator()(int, int) const { return 0; } };
struct Overloaded { int operator()(int) const { return 0; } int operator()(long) const { return 0; } };
struct ConvArg { ConvArg(int); };
struct TakesConvArg { int operator()(const ConvArg&) const { return 0; } };
struct ThrowingCopy { ThrowingCopy(); ThrowingCopy(const ThrowingCopy&); int operator()(int) const; };
struct NoDef { NoDef(); int operator()(int) const; private: NoDef(const NoDef&); };
struct TakesLong { int operator()(long a) const { return (int)a; } };
struct TakesRef { int operator()(int& a) const { return a; } };
struct TakesConstRef { int operator()(const int& a) const { return a; } };
struct ReturnsShort { short operator()(int a) const { return (short)a; } };
struct ReturnsRef { int& operator()(int& a) const { return a; } };
struct TemplatedOp { template <typename T> int operator()(T a) const { return (int)a; } };
struct RefQualified { int operator()(int a) const { return a; } };
struct C { int m(int a) const { return a; } static int s(int a) { return a; } };
struct MemberData { int v; };
struct RefwrapTarget { int operator()(int a) const { return a; } };
struct ConvToInt { operator int() const { return 0; } };
struct ExplicitRet { explicit ExplicitRet(int); };
struct RetExplicit { ExplicitRet operator()(int a) const; };
struct VolOp { int operator()(int a) volatile { return a; } };
struct CvOp { int operator()(int a) const volatile { return a; } };

struct LongArg { int operator()(long a) const { return (int)a; } };
struct ULongArg { int operator()(unsigned long a) const { return (int)a; } };
struct DoubleArg { int operator()(double a) const { return (int)a; } };
struct PrivCopy { public: PrivCopy(); int operator()(int a) const { return a; } private: PrivCopy(const PrivCopy&); };
struct DtorThrow { DtorThrow(); DtorThrow(const DtorThrow&); int operator()(int a) const; ~DtorThrow(); };
struct DtorNoThrow { DtorNoThrow(); DtorNoThrow(const DtorNoThrow&); int operator()(int a) const; ~DtorNoThrow(); };
int free0();
int free1(int);
long free1long(int);
void free1void(int);
int* free1ptr(int);

#define V(expr) (std::cout << (#expr) << "=" << (((expr)) ? 1 : 0) << "\n")

#define MATRIX(SIG)                                                            \
  V((ns::is_constructible<ns::function<SIG>, Nullary>::value));                \
  V((ns::is_constructible<ns::function<SIG>, Unary>::value));                  \
  V((ns::is_constructible<ns::function<SIG>, UnaryLongRet>::value));           \
  V((ns::is_constructible<ns::function<SIG>, UnaryVoidRet>::value));           \
  V((ns::is_constructible<ns::function<SIG>, UnaryRefArg>::value));            \
  V((ns::is_constructible<ns::function<SIG>, UnaryConstRefArg>::value));       \
  V((ns::is_constructible<ns::function<SIG>, UnaryConstOnly>::value));         \
  V((ns::is_constructible<ns::function<SIG>, NotCallable>::value));            \
  V((ns::is_constructible<ns::function<SIG>, NonCopyableUnary>::value));       \
  V((ns::is_constructible<ns::function<SIG>, PrivateCall>::value));            \
  V((ns::is_constructible<ns::function<SIG>, AbstractCall>::value));           \
  V((ns::is_constructible<ns::function<SIG>, EightArgs>::value));              \
  V((ns::is_constructible<ns::function<SIG>, NineArgs>::value));               \
  V((ns::is_constructible<ns::function<SIG>, TwoArgs>::value));                \
  V((ns::is_constructible<ns::function<SIG>, Overloaded>::value));            \
  V((ns::is_constructible<ns::function<SIG>, TakesConvArg>::value));           \
  V((ns::is_constructible<ns::function<SIG>, ThrowingCopy>::value));           \
  V((ns::is_constructible<ns::function<SIG>, NoDef>::value));                  \
  V((ns::is_constructible<ns::function<SIG>, int (*)()>::value));              \
  V((ns::is_constructible<ns::function<SIG>, int (*)(int)>::value));           \
  V((ns::is_constructible<ns::function<SIG>, long (*)(int)>::value));          \
  V((ns::is_constructible<ns::function<SIG>, void (*)(int)>::value));          \
  V((ns::is_assignable<ns::function<SIG>&, Nullary>::value));                  \
  V((ns::is_assignable<ns::function<SIG>&, Unary>::value));                    \
  V((ns::is_assignable<ns::function<SIG>&, NotCallable>::value));              \
  V((ns::is_assignable<ns::function<SIG>&, int (*)(int)>::value));              \
  V((ns::is_constructible<ns::function<SIG>, TakesLong>::value));             \
  V((ns::is_constructible<ns::function<SIG>, TakesRef>::value));              \
  V((ns::is_constructible<ns::function<SIG>, TakesConstRef>::value));         \
  V((ns::is_constructible<ns::function<SIG>, ReturnsShort>::value));          \
  V((ns::is_constructible<ns::function<SIG>, ReturnsRef>::value));            \
  V((ns::is_constructible<ns::function<SIG>, TemplatedOp>::value));           \
  V((ns::is_constructible<ns::function<SIG>, C>::value));                     \
  V((ns::is_constructible<ns::function<SIG>, ConvToInt>::value));             \
  V((ns::is_constructible<ns::function<SIG>, ns::reference_wrapper<RefwrapTarget> >::value)); \
  V((ns::is_constructible<ns::function<SIG>, int (C::*)(int) const>::value)); \
  V((ns::is_constructible<ns::function<SIG>, int C::*>::value));               \
  V((ns::is_constructible<ns::function<SIG>, RetExplicit>::value));           \
  V((ns::is_constructible<ns::function<SIG>, VolOp>::value));                 \
  V((ns::is_constructible<ns::function<SIG>, CvOp>::value));                  \
  V((ns::is_constructible<ns::function<SIG>, LongArg>::value));               \
  V((ns::is_constructible<ns::function<SIG>, ULongArg>::value));              \
  V((ns::is_constructible<ns::function<SIG>, DoubleArg>::value));             \
  V((ns::is_constructible<ns::function<SIG>, PrivCopy>::value));              \
  V((ns::is_constructible<ns::function<SIG>, DtorThrow>::value));             \
  V((ns::is_constructible<ns::function<SIG>, DtorNoThrow>::value))

int main()
{
#ifdef REF
#endif
  std::cout << "== fn0\n"; MATRIX(int());
  std::cout << "== fn1\n"; MATRIX(int(int));
  std::cout << "== fn2\n"; MATRIX(int(int, int));
  std::cout << "== fn8\n"; MATRIX(int(int,int,int,int,int,int,int,int));
  std::cout << "== fnv\n"; MATRIX(void(int));
  std::cout << "== fnl\n"; MATRIX(long(int));
  std::cout << "== fnp\n"; MATRIX(int*(int));
  std::cout << "== fnlongarg\n"; MATRIX(int(long));
  (void)&free0; (void)&free1; (void)&free1long; (void)&free1void; (void)&free1ptr;
  return 0;
}
