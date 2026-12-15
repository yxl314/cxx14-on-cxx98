// 1.0.8 B 收口（meta 组）跨标准档差分驱动：同一矩阵在 C++98+cxx14 与
// C++14+std 两档输出逐行文本，由 run_cross_mode_diff.sh 比较。
// 覆盖：constructible/assignable/destructible 家族、trivial/nothrow、
// is_convertible、common_type 1~8 元、aligned_storage/aligned_union/
// alignment_of、underlying_type、add_rvalue_reference、integral_constant。
#include "cross_mode_matrix.hpp"
#define GROUP(tag) std::cout << "== " << (tag) << "\n"
#define TCASE(T) do { std::cout << "# " << #T << "\n"; constructible_0<T>(); } while (0)

int main()
{
  GROUP("constructible0");
  TCASE(Trivial); TCASE(Empty); TCASE(WithInt); TCASE(NonTrivialDtor);
  TCASE(ThrowDtor); TCASE(PrivDtor); TCASE(Poly); TCASE(Abstract);
  TCASE(Ctor1); TCASE(Ctor2); TCASE(Multi8); TCASE(Copyable); TCASE(NoCopy);
  TCASE(PrivDefault); TCASE(NoAssign); TCASE(U); TCASE(E1);
  TCASE(int); TCASE(long); TCASE(double); TCASE(int*); TCASE(int&);
  TCASE(const int&); TCASE(pmf); TCASE(pmd);
#undef TCASE

  GROUP("constructible");
#define C1(T) do { std::cout << "# " << #T ",1\n"; constructible_1<T>(); } while (0)
#define C2(T) do { std::cout << "# " << #T ",2\n"; constructible_2<T>(); } while (0)
#define C8(T) do { std::cout << "# " << #T ",8\n"; constructible_8<T>(); } while (0)
  C1(int); C1(long); C1(double); C1(Trivial); C1(Ctor1); C1(Ctor2); C1(Multi8);
  C2(int); C2(Ctor2); C2(Multi8);
  C8(Multi8); C8(Ctor1); C8(NoCopy); C8(Trivial);
  C1(Copyable); C1(NoCopy); C1(PrivDefault); C1(E1);
#undef C1
#undef C2
#undef C8

  GROUP("assignable");
#define AC(T) do { std::cout << "# " << #T "\n"; assignable<T>(); } while (0)
  AC(int); AC(long); AC(double); AC(int*); AC(pmf); AC(pmd); AC(Trivial);
  AC(NonTrivialDtor); AC(ThrowDtor); AC(NoAssign); AC(Copyable); AC(C); AC(U); AC(E1);
#undef AC
  V((ns::is_assignable<int&, double>::value));
  V((ns::is_assignable<int, int>::value));
  V((ns::is_assignable<int&, int&>::value));
  V((ns::is_assignable<int&, const int&>::value));
  V((ns::is_assignable<int*, int*>::value));

  GROUP("properties");
#define PR(T) do { std::cout << "# " << #T "\n"; property<T>(); } while (0)
  PR(Trivial); PR(Empty); PR(WithInt); PR(NonTrivialDtor); PR(ThrowDtor);
  PR(Ctor1); PR(Ctor2); PR(Multi8); PR(Copyable); PR(NoCopy); PR(PrivDefault);
  PR(NoAssign); PR(Poly); PR(Abstract); PR(C); PR(U); PR(E1); PR(int); PR(long);
  PR(double); PR(int*); PR(pmf); PR(pmd); PR(fp0);
#undef PR

  GROUP("convertible");
#define CONV(F, T) do { std::cout << "# " #F " -> " #T "\n"; V((ns::is_convertible<F, T>::value)); } while (0)
  CONV(int, int); CONV(int, long); CONV(int, double); CONV(int, bool);
  CONV(int, int*); CONV(int, void*); CONV(int, const int*);
  CONV(int, int&); CONV(int, const int&); CONV(int, Trivial);
  CONV(int, E1); CONV(int, Poly); CONV(int, Abstract); CONV(int, char*);
  CONV(double, int); CONV(char, int); CONV(int*, void*); CONV(void*, int*);
  CONV(C*, void*); CONV(C*, Trivial*); CONV(C*, Abstract*);
  CONV(Trivial, int); CONV(Trivial, Trivial); CONV(Trivial, Trivial&);
  CONV(Trivial, Poly); CONV(NonTrivialDtor, int); CONV(NonTrivialDtor, NonTrivialDtor);
  CONV(Poly, int); CONV(Poly, Poly&); CONV(Abstract, int); CONV(Abstract, Abstract&);
  CONV(E1, int); CONV(E1, long); CONV(E1, E1); CONV(E1, E2);
  CONV(int&, int); CONV(int&, int&); CONV(int&, const int&); CONV(const int&, int);
  CONV(fp0, void*); CONV(fp0, int*); CONV(pmf, void*); CONV(pmd, void*);
  CONV(NoCopy, NoCopy); CONV(NoCopy, NoCopy&); CONV(NoCopy&, NoCopy);
#undef CONV

  GROUP("alignment_of");
#define AO(T) do { std::cout << "# " #T "\n"; alignment_of_probe<T>(); } while (0)
  AO(char); AO(short); AO(int); AO(long); AO(double); AO(long double); AO(void*);
  AO(C); AO(Trivial); AO(NonTrivialDtor); AO(Poly); AO(Abstract); AO(U); AO(E1);
  AO(pmf); AO(pmd); AO(int[7]); AO(fp0);
#undef AO

  GROUP("aligned_storage_default");
#define ASD(L) do { std::cout << "# " #L "\n"; aligned_storage_default<L>(); } while (0)
  ASD(1); ASD(2); ASD(3); ASD(4); ASD(8); ASD(16); ASD(32); ASD(64);
#undef ASD
  GROUP("aligned_storage_explicit");
#define ASE(L, A) do { std::cout << "# " #L "," #A "\n"; aligned_storage_explicit<L, A>(); } while (0)
  ASE(1,1); ASE(1,2); ASE(2,2); ASE(3,2); ASE(3,4); ASE(4,4); ASE(8,8);
  ASE(8,16); ASE(16,16); ASE(16,32); ASE(32,64); ASE(64,128); ASE(100,256);
#undef ASE
  GROUP("aligned_union");
  std::cout << "# 1\n"; aligned_union_1<int>();
  std::cout << "# 2\n"; aligned_union_2<char, double>();
  std::cout << "# 3\n"; aligned_union_2<int, U>();
  std::cout << "# 4\n"; aligned_union_2<int, double>();
  std::cout << "# 5\n"; aligned_union_8<char, short, int, long, float, double, void*, int*>();
  std::cout << "# 6\n"; aligned_union_2<char, C>();

  GROUP("common_type");
  std::cout << "# 1a\n"; common_type_1<int>();
  std::cout << "# 1b\n"; common_type_1<long>();
  std::cout << "# 1c\n"; common_type_1<Trivial>();
  std::cout << "# 2a\n"; common_type_2<int, long>();
  std::cout << "# 2b\n"; common_type_2<int, double>();
  std::cout << "# 2c\n"; common_type_2<char, short>();
  std::cout << "# 2d\n"; common_type_2<int*, int*>();
  std::cout << "# 2e\n"; common_type_2<const int, int>();
  std::cout << "# 2f\n"; common_type_2<int&, int>();
  std::cout << "# 2g\n"; common_type_2<E1, int>();
  std::cout << "# 2h\n"; common_type_2<E1, E2>();
  std::cout << "# 2i\n"; common_type_2<Trivial, Trivial>();
  std::cout << "# 2j\n"; common_type_2<C, C>();
  std::cout << "# 3a\n"; common_type_3<int, long, double>();
  std::cout << "# 3b\n"; common_type_3<int, int, int>();
  std::cout << "# 8a\n"; common_type_8<char, short, int, long, float, double, unsigned, unsigned long>();
  ct_void_check<void, void>();
  ct_void_check<const void, void>();

  GROUP("underlying_type");
  std::cout << "# E1\n"; underlying_type_probe<E1>();
  std::cout << "# EBig\n"; underlying_type_probe<EBig>();

  GROUP("references");
  add_rvalue_check<int, int&>();
  add_rvalue_check<int&, int&>();
  add_rvalue_check<void, void>();

  GROUP("integral_constant");
  V((ns::integral_constant<int, 7>::value == 7));
  V((ns::integral_constant<bool, true>::value == true));
  return 0;
}
