// type_traits B 边界独立复核（C++98 档）：定长上限/内建近似/载体形态。
#include <cxx14/type_traits/type_traits.hpp>
#include <cstdio>

struct TwoCtor { TwoCtor(int, int) {} };
struct PrivCtor { private: PrivCtor(); };
struct PrivDtor { private: ~PrivDtor(); };
struct NothrowDtor { ~NothrowDtor() throw() {} };
struct Trivial1 { int x; };
struct Poly { virtual void f() {} };
struct Abstract { virtual void f() = 0; };
struct BaseP { private: BaseP(const BaseP&); };
struct DerivedP : private BaseP { };
struct NoAssign { NoAssign() {} private: NoAssign& operator=(const NoAssign&); };
enum PlainEnum { PlainE0 };
struct ConstMember { const int c; ConstMember() : c(0) {} };

#define C(x) std::printf("%-58s = %d\n", #x, (int)(x))

int main()
{
  // B01-B03: 0~8 元定长；表达式 SFINAE（C++98 档）
  C((cxx14::is_constructible<Trivial1>::value));
  C((cxx14::is_constructible<TwoCtor, int, int>::value));
  C((cxx14::is_constructible<TwoCtor, int>::value));
  C((cxx14::is_constructible<PrivCtor>::value));              // 内建档精确=0；无内建近似=1
  // B07/B10/B11/B12: copy/move 族
  C((cxx14::is_copy_constructible<Trivial1>::value));
  C((cxx14::is_move_constructible<Trivial1>::value));
  C((cxx14::is_trivially_move_constructible<Trivial1>::value));
  // B13-B21: assign 族
  C((cxx14::is_assignable<int&, int>::value));
  C((cxx14::is_assignable<NoAssign&, const NoAssign&>::value)); // 内建档精确=0
  C((cxx14::is_copy_assignable<NoAssign>::value));
  C((cxx14::is_move_assignable<NoAssign>::value));
  C((cxx14::is_trivially_move_assignable<Trivial1>::value));
  // B22-B24: destructible 族（C++98 档：非平凡 noexcept 析构近似为 false）
  C((cxx14::is_destructible<PrivDtor>::value));
  C((cxx14::is_trivially_destructible<Trivial1>::value));
  C((cxx14::is_nothrow_destructible<NothrowDtor>::value));     // C++98 档边界：非平凡但 throw() -> false
  // B25-B29: 内建近似族
  C((cxx14::is_trivial<Trivial1>::value));
  C((cxx14::is_trivially_copyable<Trivial1>::value));
  C((cxx14::is_standard_layout<Trivial1>::value));
  C((cxx14::is_polymorphic<Poly>::value));
  C((cxx14::is_abstract<Abstract>::value));
  // B30: is_convertible 私有基类边界（内建档精确=0；无内建近似=1）
  C((cxx14::is_convertible<DerivedP*, BaseP*>::value));
  C((cxx14::is_convertible<DerivedP*, void*>::value));
  // B31-B33: 对齐族
  C((cxx14::alignment_of<double>::value));
  C((sizeof(cxx14::aligned_storage<8, 8>::type)));
  C((cxx14::alignment_of<cxx14::aligned_storage<8, 8>::type>::value));
  C((sizeof(cxx14::aligned_union<1, int, double>::type)));
  C((cxx14::alignment_of<cxx14::aligned_union<1, int, double>::type>::value));
  // B34: add_rvalue_reference 在 C++98 与左值引用同值
  C((cxx14::is_same<cxx14::add_rvalue_reference<int>::type, int&>::value));  // B34: C++98 与 add_lvalue_reference 同值
  C((cxx14::is_same<cxx14::add_rvalue_reference<int&>::type, int&>::value));
  // B35: underlying_type 内建依赖
  C((sizeof(cxx14::underlying_type<PlainEnum>::type) == sizeof(int)));  // B35: 内建依赖
  // B36: common_type 1~8 元定长
  C((cxx14::is_same<cxx14::common_type<int, long>::type, long>::value));
  C((sizeof(typename cxx14::common_type<int, long, double, unsigned, short, char, long, float>::type) > 0)); // B36: 8 元特化可实例化 // B36: 8 元上限内
  C((cxx14::is_same<cxx14::aligned_union<8, char, short, int, long, float, double, long double, void*>::type, cxx14::aligned_union<8, char, short, int, long, float, double, long double, void*>::type>::value)); // B32: 8 元特化可实例化
  // A29/B5: integral_constant C++98 档运行期语义
  C((cxx14::integral_constant<int, 7>::value));
  C((cxx14::integral_constant<int, 7>()()));
  C(((int)cxx14::integral_constant<int, 7>()));
  // 复合属性
  C((cxx14::is_compound<Trivial1>::value));
  C((cxx14::is_member_pointer<int Trivial1::*>::value));
  return 0;
}
