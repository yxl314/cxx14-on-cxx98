// 1.0.8 B 收口（meta 组）跨标准档差分矩阵（只读证据；C++98 兼容）。
//
// 用途：同一类型/trait 矩阵分别编译为
//   * C++98 档 + cxx14 头（交付档）
//   * C++14 档 + std 头（参考档）
// 逐行比较输出，差异必须**恰好**落在 docs/test-contract/type_traits.md 与
// docs/API分析/api-surface/b-review/meta-extensions.md 登记的 B 边界集合内。
// REF 宏选择 std 参考档；否则使用 cxx14 公开头。运行见 run_cross_mode_diff.sh。
// Shared C++98-compatible test-type matrix for cross-mode trait comparison.
#include <cstddef>
#ifdef REF
#include <type_traits>
namespace ns = std;
#else
#include <cxx14/type_traits/type_traits.hpp>
namespace ns = cxx14;
#endif
#include <iostream>

struct Trivial { };
struct Empty { };
struct WithInt { int x; };
struct NonTrivialDtor { ~NonTrivialDtor() {} };
struct ThrowDtor { ~ThrowDtor() throw() {} };
class PrivDtor { private: ~PrivDtor(); };
struct Poly { virtual ~Poly() {} };
struct Abstract { virtual void f() = 0; virtual ~Abstract() {} };
struct Ctor1 { Ctor1(int); };
struct Ctor2 { Ctor2(int, int); };
struct Multi8 {
  Multi8(int); Multi8(int,int); Multi8(int,int,int); Multi8(int,int,int,int);
  Multi8(int,int,int,int,int); Multi8(int,int,int,int,int,int);
  Multi8(int,int,int,int,int,int,int);
  Multi8(int,int,int,int,int,int,int,int);
};
struct Copyable { Copyable(); Copyable(const Copyable&); };
class NoCopy { public: NoCopy(); private: NoCopy(const NoCopy&); };
class PrivDefault { private: PrivDefault(); };
struct NoAssign { NoAssign& operator=(const NoAssign&); NoAssign(); private: NoAssign(const NoAssign&); };
union U { int i; double d; };
enum E1 { E1v = 1 };
enum E2 { E2v = 2 };
enum EBig { EBigv = 100000 };
typedef int (*fp0)();
typedef int (*fp1)(int);
struct C { int m; int f(int); static int s(int); };
typedef int (C::*pmf)(int);
typedef int C::*pmd;

#define V(expr) (std::cout << (#expr) << "=" << (((expr)) ? 1 : 0) << "\n")
#define N(expr) (std::cout << (#expr) << "=" << static_cast<unsigned long>(expr) << "\n")

template <typename T> void constructible_0()
{
  V(ns::is_constructible<T>::value);
  V(ns::is_trivially_constructible<T>::value);
  V(ns::is_nothrow_constructible<T>::value);
  V(ns::is_default_constructible<T>::value);
  V(ns::is_trivially_default_constructible<T>::value);
  V(ns::is_nothrow_default_constructible<T>::value);
  V(ns::is_copy_constructible<T>::value);
  V(ns::is_trivially_copy_constructible<T>::value);
  V(ns::is_nothrow_copy_constructible<T>::value);
  V(ns::is_move_constructible<T>::value);
  V(ns::is_trivially_move_constructible<T>::value);
  V(ns::is_nothrow_move_constructible<T>::value);
  V(ns::is_destructible<T>::value);
  V(ns::is_trivially_destructible<T>::value);
  V(ns::is_nothrow_destructible<T>::value);
}

template <typename T> void constructible_1()
{
  V((ns::is_constructible<T, int>::value));
  V((ns::is_trivially_constructible<T, int>::value));
  V((ns::is_nothrow_constructible<T, int>::value));
}

template <typename T> void constructible_2()
{
  V((ns::is_constructible<T, int, int>::value));
  V((ns::is_trivially_constructible<T, int, int>::value));
  V((ns::is_nothrow_constructible<T, int, int>::value));
}

template <typename T> void constructible_8()
{
  V((ns::is_constructible<T, int,int,int,int,int,int,int,int>::value));
  V((ns::is_trivially_constructible<T, int,int,int,int,int,int,int,int>::value));
  V((ns::is_nothrow_constructible<T, int,int,int,int,int,int,int,int>::value));
}

template <typename T> void assignable()
{
  V((ns::is_assignable<T&, T>::value));
  V((ns::is_trivially_assignable<T&, T>::value));
  V((ns::is_nothrow_assignable<T&, T>::value));
  V(ns::is_copy_assignable<T>::value);
  V(ns::is_trivially_copy_assignable<T>::value);
  V(ns::is_nothrow_copy_assignable<T>::value);
  V(ns::is_move_assignable<T>::value);
  V(ns::is_trivially_move_assignable<T>::value);
  V(ns::is_nothrow_move_assignable<T>::value);
}

template <typename T> void property()
{
  V(ns::is_trivial<T>::value);
  V(ns::is_trivially_copyable<T>::value);
  V(ns::is_standard_layout<T>::value);
  V(ns::is_polymorphic<T>::value);
  V(ns::is_abstract<T>::value);
  N(sizeof(T));
}

template <typename T> void alignment_of_probe()
{
  N(ns::alignment_of<T>::value);
}

template < ::std::size_t L> void aligned_storage_default()
{
  N(sizeof(typename ns::aligned_storage<L>::type));
  N((ns::alignment_of<typename ns::aligned_storage<L>::type>::value));
}

template < ::std::size_t L, ::std::size_t A> void aligned_storage_explicit()
{
  N(sizeof(typename ns::aligned_storage<L, A>::type));
  N((ns::alignment_of<typename ns::aligned_storage<L, A>::type>::value));
}

template <typename T1> void aligned_union_1()
{
  N(sizeof(typename ns::aligned_union<0, T1>::type));
  N((ns::aligned_union<0, T1>::alignment_value));
}

template <typename T1, typename T2> void aligned_union_2()
{
  N(sizeof(typename ns::aligned_union<0, T1, T2>::type));
  N((ns::aligned_union<0, T1, T2>::alignment_value));
}

template <typename T1, typename T2, typename T3, typename T4,
          typename T5, typename T6, typename T7, typename T8>
void aligned_union_8()
{
  N(sizeof(typename ns::aligned_union<0, T1, T2, T3, T4, T5, T6, T7, T8>::type));
  N((ns::aligned_union<0, T1, T2, T3, T4, T5, T6, T7, T8>::alignment_value));
}

template <typename T1> void common_type_1()
{
  typedef typename ns::common_type<T1>::type R;
  N(sizeof(R));
  V((ns::is_same<R, int>::value));
  V((ns::is_same<R, long>::value));
  V((ns::is_same<R, unsigned int>::value));
  V((ns::is_same<R, unsigned long>::value));
  V((ns::is_same<R, double>::value));
  V((ns::is_same<R, float>::value));
  V((ns::is_same<R, int*>::value));
  V((ns::is_same<R, void>::value));
  V((ns::is_same<R, Trivial>::value));
  V((ns::is_same<R, C>::value));
}

template <typename T1, typename T2> void common_type_2()
{
  typedef typename ns::common_type<T1, T2>::type R;
  N(sizeof(R));
  V((ns::is_same<R, int>::value));
  V((ns::is_same<R, long>::value));
  V((ns::is_same<R, unsigned int>::value));
  V((ns::is_same<R, unsigned long>::value));
  V((ns::is_same<R, double>::value));
  V((ns::is_same<R, float>::value));
  V((ns::is_same<R, int*>::value));
  V((ns::is_same<R, void>::value));
  V((ns::is_same<R, Trivial>::value));
  V((ns::is_same<R, C>::value));
}

template <typename T1, typename T2, typename T3> void common_type_3()
{
  typedef typename ns::common_type<T1, T2, T3>::type R;
  N(sizeof(R));
  V((ns::is_same<R, int>::value));
  V((ns::is_same<R, long>::value));
  V((ns::is_same<R, double>::value));
  V((ns::is_same<R, int*>::value));
}

template <typename T1, typename T2, typename T3, typename T4,
          typename T5, typename T6, typename T7, typename T8>
void common_type_8()
{
  typedef typename ns::common_type<T1, T2, T3, T4, T5, T6, T7, T8>::type R;
  N(sizeof(R));
  V((ns::is_same<R, int>::value));
  V((ns::is_same<R, long>::value));
  V((ns::is_same<R, double>::value));
  V((ns::is_same<R, unsigned long>::value));
  V((ns::is_same<R, void>::value));
}

template <typename E> void underlying_type_probe()
{
  typedef typename ns::underlying_type<E>::type R;
  N(sizeof(R));
  V((ns::is_same<R, int>::value));
  V((ns::is_same<R, unsigned int>::value));
  V((ns::is_same<R, long>::value));
  V((ns::is_same<R, unsigned long>::value));
}

template <typename T1, typename T2> void ct_void_check()
{
  V((ns::is_same<typename ns::common_type<T1, T2>::type, void>::value));
}

template <typename T, typename U> void add_rvalue_check()
{
  V((ns::is_same<typename ns::add_rvalue_reference<T>::type, U>::value));
}
