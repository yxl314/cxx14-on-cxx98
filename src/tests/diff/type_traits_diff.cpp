// ===========================================================================
// type_traits_diff.cpp —— cxx14::type_traits 与真 std::<type_traits> 的差分测试
//
// 仅开发机运行（C++14 / C++17），**不加入 C++98 的 CMake 测试集**
// （CMake 只发现 src/tests/*.cpp，本文件在 src/tests/diff/ 下不会被自动编入）。
//
// 方法：同一个 TU 同时包含 <type_traits> 与 <cxx14/type_traits/type_traits.hpp>，
// 对大规模类型矩阵逐 trait 比较 std::X<T> 与 cxx14::X<T>：
//   * 等价项：值/类型必须完全一致，不一致打印 MISMATCH；
//   * 近似项（docs/类型萃取_C++14对齐.md 已记录）：不一致符合预期，报告里
//     人工归类（本程序只负责把全部不一致打印出来，便于统计）。
//
// 编译运行（dev，g++/clang 各一次）：
//   g++ -std=c++14 -Wall -Wextra -pedantic -Werror -I src/include
//       src/tests/diff/type_traits_diff.cpp -o /tmp/ttdiff && /tmp/ttdiff
//   g++ -std=c++17 ... （C++17 段额外覆盖 conjunction/disjunction/negation）
//   clang++ 同理。
//
// 退出码：0 = 没有未归类的不一致（由 KNOWN 表过滤后）；1 = 有真 bug。
// ===========================================================================

#include <type_traits>

#include <cstdio>
#include <cstring>

#include <cxx14/type_traits/type_traits.hpp>

#if __cplusplus < 201402L
#error "本差分 TU 需 -std=c++14 或更高（仅开发机运行，不进 C++98 构建）"
#endif

/* ===========================================================================
 * 1. 类型矩阵（全部用 typedef，避免宏实参含逗号）
 * =========================================================================== */

/* —— 基本类型与 cv 组合 —— */
typedef bool TyBool;
typedef char TyChar;
typedef signed char TySChar;
typedef unsigned char TyUChar;
typedef wchar_t TyWChar;
typedef short TyShort;
typedef unsigned short TyUShort;
typedef int TyInt;
typedef unsigned int TyUInt;
typedef long TyLong;
typedef unsigned long TyULong;
typedef long long TyLLong;
typedef unsigned long long TyULLong;
typedef float TyFloat;
typedef double TyDouble;
typedef long double TyLDouble;
typedef const int TyConstInt;
typedef volatile int TyVolatileInt;
typedef const volatile int TyCVInt;
typedef const void TyConstVoid;
typedef volatile void TyVolatileVoid;
typedef const volatile void TyCVVoid;

#if __cplusplus >= 201103L
typedef char16_t TyChar16;
typedef char32_t TyChar32;
typedef decltype(nullptr) TyNullptr;
#endif

/* —— 枚举 —— */
enum PlainEnum
{
	pe0 = 0
};
enum class ScopedEnum : short
{
	se0 = 0
};
enum class ScopedEnumU : unsigned char
{
	seu0 = 0
};
typedef PlainEnum TyPlainEnum;
typedef ScopedEnum TyScopedEnum;
typedef ScopedEnumU TyScopedEnumU;
typedef const PlainEnum TyConstEnum;

/* —— 类/联合 —— */
struct Empty
{
};
struct NonEmpty
{
	int x;
};
struct Polymorphic
{
	virtual ~Polymorphic();
};
struct Abstract
{
	virtual void f() = 0;
};
struct FinalClass final
{
};
struct Base
{
	int b;
};
struct Derived : Base
{
	int d;
};
struct Derived2 : Derived
{
};
struct PrivateDerived : private Base
{
};
struct ProtectedDerived : protected Base
{
};
struct PrivBase
{
};
struct PrivDerived : private PrivBase
{
};
struct Base1
{
	int x;
};
struct Base2
{
	int y;
};
struct Diamond : Base1, Base2
{
};
struct AmbiguousBase1 : Base
{
};
struct AmbiguousBase2 : Base
{
};
struct AmbiguousDerived : AmbiguousBase1, AmbiguousBase2
{
};
struct Incomplete;

struct WithMembers
{
	int obj;
	void fn();
	void cfn() const;
	void vfn() volatile;
};

struct alignas(16) Aligned16
{
	char c;
};
struct alignas(64) Aligned64
{
	char c;
};
struct alignas(8) Aligned8
{
	int i;
};

typedef Empty TyEmpty;
typedef NonEmpty TyNonEmpty;
typedef Polymorphic TyPolymorphic;
typedef FinalClass TyFinalClass;
typedef Base TyBase;
typedef Derived TyDerived;
typedef Derived2 TyDerived2;
typedef PrivateDerived TyPrivateDerived;
typedef ProtectedDerived TyProtectedDerived;
typedef PrivDerived TyPrivDerived;
typedef PrivBase TyPrivBase;
typedef Diamond TyDiamond;
typedef AmbiguousDerived TyAmbiguousDerived;
typedef Base1 TyBase1;
typedef Base2 TyBase2;
typedef WithMembers TyWithMembers;
typedef Aligned16 TyAligned16;
typedef Aligned64 TyAligned64;
typedef Aligned8 TyAligned8;

union PlainUnion
{
	int i;
	double d;
};
union SmallUnion
{
	char c;
	unsigned char uc;
};
typedef PlainUnion TyPlainUnion;
typedef SmallUnion TySmallUnion;

struct CharMember
{
	char c;
};
struct TwoCharMembers
{
	char c1;
	char c2;
};
typedef CharMember TyCharMember;
typedef TwoCharMembers TyTwoCharMembers;
typedef CharMember TyCharMember;
struct EmptyFinal final
{
};
struct FinalDerived final : Base
{
};
typedef EmptyFinal TyEmptyFinal;
typedef FinalDerived TyFinalDerived;

/* —— 函数类型（0~8 元 + 省略号 + cv/ref 限定，C++11 部分按标准守卫）—— */
typedef void Fn0();
typedef void Fn1(int);
typedef int Fn1i(int);
typedef void Fn2(int, int);
typedef void Fn3(int, int, int);
typedef void Fn4(int, int, int, int);
typedef void Fn5(int, int, int, int, int);
typedef void Fn6(int, int, int, int, int, int);
typedef void Fn7(int, int, int, int, int, int, int);
typedef void Fn8(int, int, int, int, int, int, int, int);
typedef void FnVar(int, ...);
typedef void FnEllipsis(...);
typedef void FnNoParamVar(...);
typedef double FnRet(double, char);
typedef void FnRefQual() &;
typedef void FnRefQualR() &&;
typedef void FnCv() const;
typedef void FnVolatile() volatile;
typedef void FnCvVol() const volatile;
typedef void FnCvArgs(int) const;

/* —— 指针 —— */
typedef int TyIntPtr;
typedef const int TyConstIntPtr;
typedef int *TyPtrInt;
typedef const int *TyPtrConstInt;
typedef volatile int *TyPtrVolInt;
typedef int *const TyConstPtrInt;
typedef int **TyPtrPtrInt;
typedef void *TyVoidPtr;
typedef const void *TyConstVoidPtr;
typedef int (*TyFnPtr0)();
typedef int (*TyFnPtr2)(int, char);
typedef int *(*TyPtrToArrPtr)[3];
typedef int TyMemberObj; /* 占位，成员指针在下方 WithMembers 之后定义 */

/* —— 成员指针 —— */
typedef int WithMembers::*MObjPtr;
typedef void (WithMembers::*MFnPtr)();
typedef void (WithMembers::*CMFnPtr)() const;
typedef void (WithMembers::*VMFnPtr)() volatile;
typedef void (WithMembers::*CVMFnPtr)() const volatile;
typedef int WithMembers::*const CConstMObjPtr;
typedef MObjPtr *MPtrPtr; /* 成员对象指针的指针 */
typedef void (WithMembers::*RefMFnPtr)() &;
typedef void (WithMembers::*RefMFnPtrR)() &&;
typedef void (WithMembers::*CVRefMFnPtr)() const &;
/* C++11 独占的右值引用类型（语言范围外，仅作差分边界登记） */
#if __cplusplus >= 201103L
typedef int &&TyIntRRef;
typedef const int &&TyConstIntRRef;
#endif

/* —— 数组 —— */
typedef int Arr3[3];
typedef int Arr34[3][4];
typedef int Arr234[2][3][4];
typedef int ArrU[];
typedef int ArrU4[][4];
typedef const int CArr3[3];
typedef char ArrChar10[10];
typedef int (*ArrPtr3)[3];

/* —— 引用（C++98 可表达的左值引用）—— */
typedef int &TyIntRef;
typedef const int &TyConstIntRef;
typedef volatile int &TyVolatileIntRef;
typedef int (&ArrRef3)[3];
typedef void (&FnRef0)();
typedef int (&IntFnRef1)(int);
typedef Base &TyBaseRef;
typedef Derived &TyDerivedRef;

/* —— 可转换/可构造性相关的用户类型 —— */
struct ConvertibleToInt
{
	operator int() const;
};
struct ConvertibleToBase
{
	operator Base &() const;
};
struct ExplicitIntCtor
{
	explicit ExplicitIntCtor(int);
};
struct IntCtor
{
	IntCtor(int);
};
struct NoCopy
{
	NoCopy(const NoCopy &) = delete;
	NoCopy &operator=(const NoCopy &) = delete;
};
struct BaseToDerived
{
};

/* ===========================================================================
 * 2. 报告设施
 * =========================================================================== */

static int g_checks = 0;
static int g_mismatch = 0;
static int g_known = 0;

/* 文档化近似 / C++98 语言范围外的已知不一致：trait 名 + 类型名子串。
   匹配到的不计入 MISMATCH（报告 KNOWN 行）。清单来源：
   docs/类型萃取_C++14对齐.md §5「与 std 的行为差异清单」与 §8.3。 */
struct KnownDiff
{
	const char *trait;
	const char *type_hint;
};

static const KnownDiff k_known[] = {
    /* is_class<union> 为本库已知近似（文档 §5.1）；is_empty/is_base_of 随之受影响 */
    {"is_class", "Union"},
    {"is_base_of", "Union"},
    /* char16_t / char32_t（C++11 新增算术类型，C++98 类型空间外） */
    {"is_arithmetic", "Char16"},
    {"is_fundamental", "Char16"},
    {"is_compound", "Char16"},
    {"is_enum", "Char16"},
    {"is_arithmetic", "Char32"},
    {"is_fundamental", "Char32"},
    {"is_compound", "Char32"},
    {"is_enum", "Char32"},
    /* nullptr_t（C++11 新增基础类型，C++98 类型空间外） */
    {"is_fundamental", "Nullptr"},
    {"is_compound", "Nullptr"},
    /* ref 限定成员函数指针（C++11 独占类型） */
    {"is_member_function_pointer", "RefMFn"},
    {"is_member_object_pointer", "RefMFn"},
    /* 右值引用类型（C++11 独占） */
    {"is_enum", "RRef"},
    {"is_scalar", "RRef"},
    /* ref 限定函数类型（C++11 独占语法） */
    {"is_enum", "RefQual"},
    {"is_object", "RefQual"},
    {"is_scalar", "RefQual"},
    {"is_empty", "CharMember"},
    {"is_empty", "TwoCharMembers"},
    {"is_final", "FinalDerived"},
    {"is_member_function_pointer", "RefQual"},
    {"is_member_object_pointer", "RefQual"},
    {"is_function", "RefQual"},
    /* is_empty 用 sizeof==1 近似：单 char 成员的类判真（文档 §5.2） */
    {"is_empty", "SmallUnion"},
    {"is_empty", "FullCharClass"},
    {"is_empty", "CharClass"},
    /* is_final 恒 false（文档 §5.3） */
    {"is_final", "FinalClass"},
    {"is_final", "EmptyFinal"},
    /* is_null_pointer 恒 false（C++98 无 nullptr_t，文档 §5.4）：
       仅在 C++14 TU 中拿 nullptr_t 做比较时出现 */
    {"is_null_pointer", "Nullptr"},
    {"is_enum", "Nullptr"},
    /* is_convertible：目标为引用时偏宽松、declval 给左值引用（文档 §5.5） */
    {"is_convertible", "&&"},
    /* is_rvalue_reference 恒 false（C++98 类型空间无右值引用，文档 §5.4/8.3） */
    {"is_rvalue_reference", "RRef"},
    {"is_reference", "RRef"},
    {"is_object", "RRef"},
    {"is_compound", "RRef"},
    {"is_lvalue_reference", "RRef"},
    /* is_function / is_member_function_pointer：元数与 cv/ref 限定覆盖上限 */
    {"is_function", "Cv"},
    {"is_function", "Volatile"},
    {"is_function", "RefQual"},
    {"is_member_function_pointer", "RefQual"},
    /* is_integral 不含 char16_t/char32_t（C++98 不存在的类型，文档 §5.10） */
    {"is_integral", "Char16"},
    {"is_integral", "Char32"},
    {"is_signed", "Char16"},
    {"is_unsigned", "Char16"},
    {"is_signed", "Char32"},
    {"is_unsigned", "Char32"},
    /* 成员函数指针的 ref 限定形态（C++11 类型，C++98 无对应形态） */
    {"is_member_object_pointer", "RefQual"},
    /* 本库不模拟的名字不会出现在本程序里（只比较已实现项） */
};

static bool is_known(const char *trait, const char *type)
{
	for (std::size_t i = 0; i < sizeof(k_known) / sizeof(k_known[0]); ++i)
	{
		if (std::strcmp(k_known[i].trait, trait) == 0
		    && std::strstr(type, k_known[i].type_hint) != 0)
			return true;
	}
	return false;
}

static void report_value(const char *trait, const char *type, bool std_v,
                         bool cxx_v)
{
	++g_checks;
	if (std_v == cxx_v)
		return;
	if (is_known(trait, type))
	{
		++g_known;
		std::printf("KNOWN    %-32s type=%-24s std=%d cxx14=%d\n", trait, type,
		            (int)std_v, (int)cxx_v);
		return;
	}
	++g_mismatch;
	std::printf("MISMATCH %-32s type=%-24s std=%d cxx14=%d\n", trait, type,
	            (int)std_v, (int)cxx_v);
}

static void report_type(const char *trait, const char *type)
{
	++g_checks;
	if (is_known(trait, type))
	{
		++g_known;
		std::printf("KNOWN    %-32s type=%-24s (type differs)\n", trait, type);
		return;
	}
	++g_mismatch;
	std::printf("MISMATCH %-32s type=%-24s (type differs)\n", trait, type);
}

/* ===========================================================================
 * 3. 通用判定（对矩阵里所有类型都安全的 trait）
 * =========================================================================== */

#define DIFF_BOOL(Trait)                                                      \
	do                                                                        \
	{                                                                         \
		report_value(#Trait, tname, (bool)std::Trait<T>::value,               \
		             (bool)cxx14::Trait<T>::value);                           \
	} while (0)

/* 只比较"两边都对任意类型有定义"的 trait（59 个已实现名中可安全实例化的
   那部分；is_base_of/is_convertible/is_empty/is_final/common_type 等按类型
   分组的检查在下面单独的 checker 里做）。 */
template <typename T>
static void diff_any_type(const char *tname)
{
	DIFF_BOOL(is_void);
	DIFF_BOOL(is_integral);
	DIFF_BOOL(is_floating_point);
	DIFF_BOOL(is_array);
	DIFF_BOOL(is_pointer);
	DIFF_BOOL(is_lvalue_reference);
	DIFF_BOOL(is_rvalue_reference);
	DIFF_BOOL(is_reference);
	DIFF_BOOL(is_member_object_pointer);
	DIFF_BOOL(is_member_function_pointer);
	DIFF_BOOL(is_member_pointer);
	DIFF_BOOL(is_enum);
	DIFF_BOOL(is_class);
	DIFF_BOOL(is_function);
	DIFF_BOOL(is_arithmetic);
	DIFF_BOOL(is_fundamental);
	DIFF_BOOL(is_object);
	DIFF_BOOL(is_scalar);
	DIFF_BOOL(is_compound);
	DIFF_BOOL(is_signed);
	DIFF_BOOL(is_unsigned);
	DIFF_BOOL(is_const);
	DIFF_BOOL(is_volatile);
#if __cplusplus >= 201402L
	DIFF_BOOL(is_null_pointer);
#endif
}

/* 变换类：比较 type 身份（两边都必须能实例化；不能被实例化的类型不进本组）。 */
#define DIFF_TYPE(Trait)                                                      \
	do                                                                        \
	{                                                                         \
		++g_checks;                                                           \
		if (!std::is_same<typename std::Trait<T>::type,                       \
		                  typename cxx14::Trait<T>::type>::value)             \
			report_type(#Trait, tname);                                       \
	} while (0)

template <typename T>
static void diff_transform_any(const char *tname)
{
	DIFF_TYPE(remove_const);
	DIFF_TYPE(remove_volatile);
	DIFF_TYPE(remove_cv);
	DIFF_TYPE(add_const);
	DIFF_TYPE(add_volatile);
	DIFF_TYPE(add_cv);
	DIFF_TYPE(remove_reference);
	DIFF_TYPE(add_lvalue_reference);
	DIFF_TYPE(remove_pointer);
	DIFF_TYPE(add_pointer);
	DIFF_TYPE(remove_extent);
	DIFF_TYPE(remove_all_extents);
	DIFF_TYPE(decay);
}

/* extent / rank：值比较 */
template <typename T, unsigned Dim>
static void diff_extent_one(const char *tname);

template <typename T>
static void diff_extent_0_to_4(const char *tname);

template <typename T>
static void diff_array_props(const char *tname)
{
	report_value("rank", tname, (bool)std::rank<T>::value,
	             (bool)cxx14::rank<T>::value);
	++g_checks;
	if (std::rank<T>::value != cxx14::rank<T>::value)
	{
		if (!is_known("rank", tname))
		{
			++g_mismatch;
			std::printf("MISMATCH %-32s type=%-24s std=%d cxx14=%d\n", "rank",
			            tname, (int)std::rank<T>::value,
			            (int)cxx14::rank<T>::value);
		}
	}
	/* rank+1 个维度都检查（覆盖越界维度） */
	diff_extent_0_to_4<T>(tname);
}

template <typename T, unsigned Dim>
static void diff_extent_one(const char *tname)
{
	++g_checks;
	if (std::extent<T, Dim>::value != cxx14::extent<T, Dim>::value)
	{
		++g_mismatch;
		std::printf("MISMATCH %-32s type=%-24s dim=%u std=%d cxx14=%d\n",
		            "extent", tname, Dim, (int)std::extent<T, Dim>::value,
		            (int)cxx14::extent<T, Dim>::value);
	}
}

template <typename T>
static void diff_extent_0_to_4(const char *tname)
{
	diff_extent_one<T, 0>(tname);
	diff_extent_one<T, 1>(tname);
	diff_extent_one<T, 2>(tname);
	diff_extent_one<T, 3>(tname);
	diff_extent_one<T, 4>(tname);
}

/* ===========================================================================
 * 4. 分组检查：类属性 / is_empty / is_final / alignment_of
 * =========================================================================== */

template <typename T>
static void diff_class_only(const char *tname)
{
#if __cplusplus >= 201402L
	report_value("is_final", tname, (bool)std::is_final<T>::value,
	             (bool)cxx14::is_final<T>::value);
#endif
}

template <typename T>
static void diff_empty(const char *tname)
{
	report_value("is_empty", tname, (bool)std::is_empty<T>::value,
	             (bool)cxx14::is_empty<T>::value);
}

/* alignment_of：两侧对完整对象类型都可实例化 */
template <typename T>
static void diff_alignment(const char *tname)
{
	++g_checks;
	if (std::alignment_of<T>::value != cxx14::alignment_of<T>::value)
	{
		++g_mismatch;
		std::printf("MISMATCH %-32s type=%-24s std=%d cxx14=%d\n",
		            "alignment_of", tname, (int)std::alignment_of<T>::value,
		            (int)cxx14::alignment_of<T>::value);
	}
}

/* ===========================================================================
 * 5. is_base_of：公开继承对（私有/歧义基类在本库是硬错误，另有文档记录，
 *    不能在本 TU 实例化，见 docs §5.6）
 * =========================================================================== */

template <typename B, typename D>
static void diff_base_of(const char *bname, const char *dname)
{
	char buf[128];
	std::snprintf(buf, sizeof(buf), "%s->%s", bname, dname);
	report_value("is_base_of", buf, (bool)std::is_base_of<B, D>::value,
	             (bool)cxx14::is_base_of<B, D>::value);
}

/* ===========================================================================
 * 6. is_convertible：From -> To 对矩阵（全部是两侧都可实例化的安全组合）
 * =========================================================================== */

template <typename From, typename To>
static void diff_convertible(const char *fname, const char *tname)
{
	char buf[128];
	std::snprintf(buf, sizeof(buf), "%s->%s", fname, tname);
	bool s = (bool)std::is_convertible<From, To>::value;
	bool c = (bool)cxx14::is_convertible<From, To>::value;
	++g_checks;
	if (s == c)
		return;
	/* 文档化近似（docs §5.5）：本库 declval 统一给左值引用，无法还原 C++11
	   std 的"亡值→非 const 左值引用目标不可绑定"语义；目标为右值引用则属
	   C++11 语言范围外。两者都记为 KNOWN。 */
	bool ref_target_approx =
	    (std::is_lvalue_reference<To>::value
	     && !std::is_const<typename std::remove_reference<To>::type>::value)
	    || std::is_rvalue_reference<To>::value;
	if (ref_target_approx)
	{
		++g_known;
		std::printf("KNOWN    %-32s pair=%-20s std=%d cxx14=%d (引用目标近似)\n",
		            "is_convertible", buf, (int)s, (int)c);
		return;
	}
	++g_mismatch;
	std::printf("MISMATCH %-32s pair=%-20s std=%d cxx14=%d\n", "is_convertible",
	            buf, (int)s, (int)c);
}

/* ===========================================================================
 * 7. common_type：std 侧有 type 才比较（本库无公共类型是硬错误，不能实例化）
 * =========================================================================== */

template <typename T, typename U>
static void diff_common_type(const char *aname, const char *bname)
{
	char buf[128];
	std::snprintf(buf, sizeof(buf), "%s,%s", aname, bname);
	++g_checks;
	if (!std::is_same<typename std::common_type<T, U>::type,
	                  typename cxx14::common_type<T, U>::type>::value)
	{
		++g_mismatch;
		std::printf("MISMATCH %-32s pair=%s (type differs)\n", "common_type",
		            buf);
	}
}

/* ===========================================================================
 * 8. make_signed / make_unsigned：整型表（枚举不支持是文档化差异，不进表）
 * =========================================================================== */

template <typename T>
static void diff_make_signed(const char *tname)
{
	++g_checks;
	if (!std::is_same<typename std::make_signed<T>::type,
	                  typename cxx14::make_signed<T>::type>::value)
	{
		++g_mismatch;
		std::printf("MISMATCH %-32s type=%-24s (type differs)\n",
		            "make_signed", tname);
	}
}

template <typename T>
static void diff_make_unsigned(const char *tname)
{
	++g_checks;
	if (!std::is_same<typename std::make_unsigned<T>::type,
	                  typename cxx14::make_unsigned<T>::type>::value)
	{
		++g_mismatch;
		std::printf("MISMATCH %-32s type=%-24s (type differs)\n",
		            "make_unsigned", tname);
	}
}

/* ===========================================================================
 * 9. aligned_storage / aligned_union：sizeof / alignof 比较
 * =========================================================================== */

typedef char Raw[1];

template <std::size_t Len, std::size_t Align>
static void diff_aligned_storage()
{
	typedef typename std::aligned_storage<Len, Align>::type StdType;
	typedef typename cxx14::aligned_storage<Len, Align>::type CxxType;
	++g_checks;
	if (sizeof(StdType) != sizeof(CxxType)
	    || alignof(StdType) != alignof(CxxType))
	{
		++g_mismatch;
		std::printf("MISMATCH %-32s Len=%d Align=%d "
		            "std=(%d,%d) cxx14=(%d,%d)\n",
		            "aligned_storage", (int)Len, (int)Align, (int)sizeof(StdType),
		            (int)alignof(StdType), (int)sizeof(CxxType),
		            (int)alignof(CxxType));
	}
}

/* ===========================================================================
 * 10. 主函数：跑矩阵
 * =========================================================================== */

/* cv 限定函数类型可实例化"引用/指针不可构成"相关的变换：std 要求这些
   变换返回自身（add_pointer / add_lvalue_reference / add_const / decay …）。 */
template <typename T>
static void diff_transform_safe_for_abominable(const char *tname)
{
	DIFF_TYPE(remove_const);
	DIFF_TYPE(remove_volatile);
	DIFF_TYPE(remove_cv);
	DIFF_TYPE(add_const);
	DIFF_TYPE(add_volatile);
	DIFF_TYPE(add_cv);
	DIFF_TYPE(remove_reference);
	DIFF_TYPE(add_lvalue_reference);
	DIFF_TYPE(add_pointer);
	DIFF_TYPE(remove_pointer);
	DIFF_TYPE(remove_extent);
	DIFF_TYPE(remove_all_extents);
	DIFF_TYPE(decay);
}

int main()
{
	/* 10.1 通用判定 + 变换 + 数组属性（对每个类型跑一遍） */
#define RUN_ANY(Ty)                                                           \
	do                                                                        \
	{                                                                         \
		diff_any_type<Ty>(#Ty);                                               \
		diff_transform_any<Ty>(#Ty);                                          \
		diff_array_props<Ty>(#Ty);                                            \
	} while (0)

	RUN_ANY(TyBool);
	RUN_ANY(TyChar);
	RUN_ANY(TySChar);
	RUN_ANY(TyUChar);
	RUN_ANY(TyWChar);
	RUN_ANY(TyShort);
	RUN_ANY(TyUShort);
	RUN_ANY(TyInt);
	RUN_ANY(TyUInt);
	RUN_ANY(TyLong);
	RUN_ANY(TyULong);
	RUN_ANY(TyLLong);
	RUN_ANY(TyULLong);
	RUN_ANY(TyFloat);
	RUN_ANY(TyDouble);
	RUN_ANY(TyLDouble);
	RUN_ANY(TyConstInt);
	RUN_ANY(TyVolatileInt);
	RUN_ANY(TyCVInt);
	RUN_ANY(TyConstVoid);
	RUN_ANY(TyVolatileVoid);
	RUN_ANY(TyCVVoid);
#if __cplusplus >= 201103L
	RUN_ANY(TyChar16);
	RUN_ANY(TyChar32);
	RUN_ANY(TyNullptr);
#endif
	RUN_ANY(TyPlainEnum);
	RUN_ANY(TyScopedEnum);
	RUN_ANY(TyScopedEnumU);
	RUN_ANY(TyConstEnum);
	RUN_ANY(TyEmpty);
	RUN_ANY(TyNonEmpty);
	RUN_ANY(TyPolymorphic);
	RUN_ANY(TyBase);
	RUN_ANY(TyDerived);
	RUN_ANY(TyDerived2);
	RUN_ANY(TyPrivateDerived);
	RUN_ANY(TyProtectedDerived);
	RUN_ANY(TyPrivDerived);
	RUN_ANY(TyDiamond);
	RUN_ANY(TyAmbiguousDerived);
	RUN_ANY(TyWithMembers);
	RUN_ANY(TyAligned16);
	RUN_ANY(TyAligned64);
	RUN_ANY(TyAligned8);
	RUN_ANY(TyPlainUnion);
	RUN_ANY(TySmallUnion);
	RUN_ANY(TyCharMember);
	RUN_ANY(TyTwoCharMembers);
	RUN_ANY(TyEmptyFinal);
	RUN_ANY(TyFinalDerived);
	RUN_ANY(RefMFnPtr);
	RUN_ANY(RefMFnPtrR);
	RUN_ANY(CVRefMFnPtr);
#if __cplusplus >= 201103L
	/* 右值引用是 C++11 独占类型：本库的 remove_reference 等变换无法处理，
	   只跑判定组（差分中用于登记语言范围边界）。 */
#define RUN_ANY_RVREF(Ty)                                                     \
	do                                                                        \
	{                                                                         \
		diff_any_type<Ty>(#Ty);                                               \
		diff_array_props<Ty>(#Ty);                                            \
	} while (0)
	RUN_ANY_RVREF(TyIntRRef);
	RUN_ANY_RVREF(TyConstIntRRef);
#endif
	RUN_ANY(Fn0);
	RUN_ANY(Fn1);
	RUN_ANY(Fn1i);
	RUN_ANY(Fn2);
	RUN_ANY(Fn3);
	RUN_ANY(Fn4);
	RUN_ANY(Fn5);
	RUN_ANY(Fn6);
	RUN_ANY(Fn7);
	RUN_ANY(Fn8);
	RUN_ANY(FnVar);
	RUN_ANY(FnEllipsis);
	RUN_ANY(FnNoParamVar);
	RUN_ANY(FnRet);
	RUN_ANY(TyPtrInt);
	RUN_ANY(TyPtrConstInt);
	RUN_ANY(TyPtrVolInt);
	RUN_ANY(TyConstPtrInt);
	RUN_ANY(TyPtrPtrInt);
	RUN_ANY(TyVoidPtr);
	RUN_ANY(TyConstVoidPtr);
	RUN_ANY(TyFnPtr0);
	RUN_ANY(TyFnPtr2);
	RUN_ANY(TyPtrToArrPtr);
	RUN_ANY(MObjPtr);
	RUN_ANY(MFnPtr);
	RUN_ANY(CMFnPtr);
	RUN_ANY(VMFnPtr);
	RUN_ANY(CVMFnPtr);
	RUN_ANY(CConstMObjPtr);
	RUN_ANY(MPtrPtr);
	RUN_ANY(Arr3);
	RUN_ANY(Arr34);
	RUN_ANY(Arr234);
	RUN_ANY(ArrU);
	RUN_ANY(ArrU4);
	RUN_ANY(CArr3);
	RUN_ANY(ArrChar10);
	RUN_ANY(ArrPtr3);
	RUN_ANY(TyIntRef);
	RUN_ANY(TyConstIntRef);
	RUN_ANY(TyVolatileIntRef);
	RUN_ANY(ArrRef3);
	RUN_ANY(FnRef0);
	RUN_ANY(IntFnRef1);
	RUN_ANY(TyBaseRef);
	RUN_ANY(TyDerivedRef);
	RUN_ANY(ConvertibleToInt);
	RUN_ANY(ConvertibleToBase);
	RUN_ANY(ExplicitIntCtor);
	RUN_ANY(IntCtor);
	RUN_ANY(NoCopy);
	RUN_ANY(BaseToDerived);
	RUN_ANY(Incomplete);

	/* C++11 独占类型（语言范围外；add_const/add_pointer 等变换在 C++14 里对
	   cv/ref 限定函数类型本身是硬错误，故只跑判定类 + 数组属性组） */
#define RUN_ANY_ABOMINABLE(Ty)                                                \
	do                                                                        \
	{                                                                         \
		diff_any_type<Ty>(#Ty);                                               \
		diff_array_props<Ty>(#Ty);                                            \
		diff_transform_safe_for_abominable<Ty>(#Ty);                          \
	} while (0)
	RUN_ANY_ABOMINABLE(FnCv);
	RUN_ANY_ABOMINABLE(FnVolatile);
	RUN_ANY_ABOMINABLE(FnCvVol);
	RUN_ANY_ABOMINABLE(FnCvArgs);
	/* ref 限定函数类型（C++11 独占）：只跑判定组。 */
	RUN_ANY_RVREF(FnRefQual);
	RUN_ANY_RVREF(FnRefQualR);

	/* 10.2 类属性 / is_empty / is_final */
#define RUN_CLASS(Ty)                                                         \
	do                                                                        \
	{                                                                         \
		diff_empty<Ty>(#Ty);                                                  \
		diff_class_only<Ty>(#Ty);                                             \
	} while (0)
	RUN_CLASS(TyEmpty);
	RUN_CLASS(TyNonEmpty);
	RUN_CLASS(TyPolymorphic);
	RUN_CLASS(TyBase);
	RUN_CLASS(TyDerived);
	RUN_CLASS(TyFinalClass);
	RUN_CLASS(TyWithMembers);
	RUN_CLASS(TyPlainUnion); /* std::is_empty<union> 合法且为 false */
	RUN_CLASS(TySmallUnion);
	RUN_CLASS(TyCharMember);
	RUN_CLASS(TyTwoCharMembers);
	RUN_CLASS(TyEmptyFinal);
	RUN_CLASS(TyFinalDerived);
	RUN_CLASS(TyAligned16);

	/* is_final 对非类类型（std 合法且为假） */
	report_value("is_final", "int", (bool)std::is_final<int>::value,
	             (bool)cxx14::is_final<int>::value);
	report_value("is_final", "int*", (bool)std::is_final<int *>::value,
	             (bool)cxx14::is_final<int *>::value);
	report_value("is_final", "void", (bool)std::is_final<void>::value,
	             (bool)cxx14::is_final<void>::value);
	report_value("is_final", "enum", (bool)std::is_final<TyPlainEnum>::value,
	             (bool)cxx14::is_final<TyPlainEnum>::value);

	/* 10.3 alignment_of（完整对象/标量类型） */
#define RUN_ALIGN(Ty) diff_alignment<Ty>(#Ty);
	RUN_ALIGN(TyChar);
	RUN_ALIGN(TyInt);
	RUN_ALIGN(TyDouble);
	RUN_ALIGN(TyLDouble);
	RUN_ALIGN(TyAligned16);
	RUN_ALIGN(TyAligned64);
	RUN_ALIGN(TyAligned8);
	RUN_ALIGN(TyEmpty);
	RUN_ALIGN(TyDerived);
	RUN_ALIGN(TyPtrInt);
	RUN_ALIGN(Arr3);

	/* 10.4 is_base_of：公共继承 + 同型 + 无关 + cv */
#define RUN_BASE(B, D) diff_base_of<B, D>(#B, #D);
	RUN_BASE(TyBase, TyDerived);
	RUN_BASE(TyBase, TyDerived2);
	RUN_BASE(TyDerived, TyDerived2);
	RUN_BASE(TyBase, TyBase);
	RUN_BASE(TyDerived, TyDerived);
	RUN_BASE(TyDerived, TyBase);
	RUN_BASE(TyBase, TyDiamond);
	RUN_BASE(TyBase1, TyDiamond);
	RUN_BASE(TyBase2, TyDiamond);
	RUN_BASE(TyBase, TyWithMembers);
	RUN_BASE(TyBase, TyEmpty);
	diff_base_of<TyBase, int>("TyBase", "int");
	diff_base_of<int, int>("int", "int");
	diff_base_of<TyBase, TyBase &>("TyBase", "TyBase&");
	diff_base_of<TyBase, TyBase *>("TyBase", "TyBase*");
	diff_base_of<TyPlainUnion, TyPlainUnion>("TyPlainUnion", "TyPlainUnion");
	diff_base_of<TySmallUnion, TySmallUnion>("TySmallUnion", "TySmallUnion");
	diff_base_of<TyBase, TyDerived>("TyBase", "TyDerived");
	diff_base_of<const TyBase, TyDerived>("const TyBase", "TyDerived");
	diff_base_of<TyBase, const TyDerived>("TyBase", "const TyDerived");
	diff_base_of<const volatile TyBase, const volatile TyDerived2>(
	    "const volatile TyBase", "const volatile TyDerived2");
	diff_base_of<TyDerived, TyDerived2>("TyDerived", "TyDerived2");

	/* 10.5 is_convertible 对矩阵（安全组合） */
#define RUN_CONV(F, T) diff_convertible<F, T>(#F, #T);
	RUN_CONV(int, long);
	RUN_CONV(long, int);
	RUN_CONV(int, double);
	RUN_CONV(double, int);
	RUN_CONV(int, bool);
	RUN_CONV(bool, int);
	RUN_CONV(int, int);
	RUN_CONV(TyConstInt, TyInt);
	RUN_CONV(TyInt, TyConstInt);
	RUN_CONV(TyIntPtr, TyConstIntPtr);
	RUN_CONV(TyConstIntPtr, TyIntPtr);
	RUN_CONV(TyIntPtr, TyVoidPtr);
	RUN_CONV(TyVoidPtr, TyIntPtr);
	RUN_CONV(TyConstVoidPtr, TyVoidPtr);
	RUN_CONV(TyDerived, TyBase);
	RUN_CONV(TyBase, TyDerived);
	RUN_CONV(TyDerived2, TyBase);
	RUN_CONV(TyDerived2, TyBase &);
	RUN_CONV(TyDerived, TyDerived &);
	RUN_CONV(TyInt, TyIntRef);
	RUN_CONV(TyInt, TyConstIntRef);
	RUN_CONV(TyInt, TyVolatileIntRef);
	RUN_CONV(TyInt, TyIntPtr);
	RUN_CONV(TyIntPtr, TyInt);
	RUN_CONV(Arr3, TyIntPtr);
	RUN_CONV(TyIntPtr, Arr3);
	RUN_CONV(Fn0, TyFnPtr0);
	RUN_CONV(TyFnPtr0, Fn0);
	RUN_CONV(Fn1i, TyFnPtr0);
	RUN_CONV(TyEmpty *, TyVoidPtr);
	RUN_CONV(TyEmpty *, TyConstVoidPtr);
	RUN_CONV(TyIntPtr, TyPtrConstInt);
	RUN_CONV(TyPtrConstInt, TyIntPtr);
	RUN_CONV(ConvertibleToInt, int);
	RUN_CONV(ConvertibleToBase, TyBase &);
	RUN_CONV(ExplicitIntCtor, int);
	RUN_CONV(IntCtor, TyInt);
	RUN_CONV(TyInt, IntCtor);
	RUN_CONV(TyInt, ExplicitIntCtor);
	RUN_CONV(TyInt, void);
	RUN_CONV(TyVoidPtr, void);
	/* void 转换四形态 */
	RUN_CONV(void, void);
	RUN_CONV(TyConstVoid, void);
	RUN_CONV(TyVolatileVoid, void);
	RUN_CONV(TyCVVoid, void);
	RUN_CONV(void, int);
	RUN_CONV(TyConstVoid, int);
	/* 函数/数组作为目标按标准为假 */
	RUN_CONV(TyFnPtr0, Fn0);
	RUN_CONV(TyIntPtr, Arr3);
	/* 成员指针转换：Base::* -> Derived::* 合法，反向非法 */
	RUN_CONV(MObjPtr, MObjPtr);
	RUN_CONV(MFnPtr, MFnPtr);
	RUN_CONV(CMFnPtr, MFnPtr);
	RUN_CONV(MFnPtr, CMFnPtr);
	/* 类转换：转换运算符 / 派生-基类 / const 传播 */
	RUN_CONV(ConvertibleToInt, TyConstIntRef);
	RUN_CONV(ConvertibleToBase, TyBase);
	RUN_CONV(TyDerivedRef, TyBaseRef);
	RUN_CONV(TyBaseRef, TyDerivedRef);
	RUN_CONV(TyConstIntRef, TyIntRef);
	RUN_CONV(TyIntRef, TyConstIntRef);
	RUN_CONV(TyDerived2, TyDerived &);
	RUN_CONV(TyConstInt, TyInt &);
	RUN_CONV(TyConstIntRef, TyInt &);
	RUN_CONV(TyInt, TyConstIntRef);
	RUN_CONV(TyInt, TyConstVoidPtr);
	RUN_CONV(TyFnPtr2, TyConstVoidPtr);
	RUN_CONV(TyEmpty *, TyVoidPtr);
	RUN_CONV(TyEmpty *, TyEmpty *);
	RUN_CONV(TyIntRef, TyVolatileIntRef);
	RUN_CONV(TyDerivedRef, TyConstIntRef);
	RUN_CONV(TyEmpty, TyEmpty);
	RUN_CONV(TyEmpty, bool);
	RUN_CONV(TyIntPtr, bool);
	RUN_CONV(TyFnPtr0, bool);
	RUN_CONV(TyFnPtr2, TyFnPtr0);
	RUN_CONV(ArrRef3, TyIntPtr);

	/* 10.6 common_type：std 侧可实例化的组合 */
#define RUN_COMMON(A, B) diff_common_type<A, B>(#A, #B);
	RUN_COMMON(int, long);
	RUN_COMMON(long, double);
	RUN_COMMON(int, double);
	RUN_COMMON(const int &, long);
	RUN_COMMON(TyInt, TyLong);
	RUN_COMMON(TyLLong, TyInt);
	RUN_COMMON(TyDerived *, TyBase *);
	RUN_COMMON(TyBase *, TyDerived *);
	RUN_COMMON(TyConstIntPtr, TyIntPtr);
	RUN_COMMON(TyDerived *, TyDerived *);
	RUN_COMMON(TyBool, TyInt);
	RUN_COMMON(TyInt, TyInt);
	RUN_COMMON(TyPlainEnum, TyInt);
	RUN_COMMON(TyPlainEnum, TyPlainEnum);
	RUN_COMMON(TyIntRef, TyInt);
	RUN_COMMON(TyConstIntRef, TyInt);
	RUN_COMMON(TyChar, TyInt);
	RUN_COMMON(TyFloat, TyDouble);
	RUN_COMMON(TyConstInt, TyVolatileInt);
	RUN_COMMON(TyEmpty, TyEmpty);
	RUN_COMMON(TyBaseRef, TyDerivedRef);
	RUN_COMMON(TyDerivedRef, TyBaseRef);
	RUN_COMMON(Arr3, Arr3);
	RUN_COMMON(TyFnPtr0, TyFnPtr0);
	RUN_COMMON(MObjPtr, MObjPtr);
	RUN_COMMON(void, void);
	RUN_COMMON(TyConstVoid, TyConstVoid);

	/* 10.7 make_signed / make_unsigned（整型表） */
#define RUN_SIGNED(Ty)                                                        \
	do                                                                        \
	{                                                                         \
		diff_make_signed<Ty>(#Ty);                                            \
		diff_make_unsigned<Ty>(#Ty);                                          \
	} while (0)
	RUN_SIGNED(TyChar);
	RUN_SIGNED(TySChar);
	RUN_SIGNED(TyUChar);
	RUN_SIGNED(TyShort);
	RUN_SIGNED(TyUShort);
	RUN_SIGNED(TyInt);
	RUN_SIGNED(TyUInt);
	RUN_SIGNED(TyLong);
	RUN_SIGNED(TyULong);
	RUN_SIGNED(TyLLong);
	RUN_SIGNED(TyULLong);
	RUN_SIGNED(TyWChar);
	RUN_SIGNED(TyConstInt);
	RUN_SIGNED(TyVolatileInt);
	RUN_SIGNED(TyCVInt);

	/* 10.8 aligned_storage：Len × Align 网格 */
	diff_aligned_storage<1, 1>();
	diff_aligned_storage<1, 2>();
	diff_aligned_storage<1, 4>();
	diff_aligned_storage<1, 8>();
	diff_aligned_storage<1, 16>();
	diff_aligned_storage<1, 32>();
	diff_aligned_storage<1, 64>();
	diff_aligned_storage<2, 2>();
	diff_aligned_storage<3, 1>();
	diff_aligned_storage<3, 4>();
	diff_aligned_storage<3, 8>();
	diff_aligned_storage<3, 16>();
	diff_aligned_storage<5, 8>();
	diff_aligned_storage<7, 16>();
	diff_aligned_storage<8, 8>();
	diff_aligned_storage<12, 16>();
	diff_aligned_storage<16, 16>();
	diff_aligned_storage<24, 8>();
	diff_aligned_storage<32, 32>();
	diff_aligned_storage<48, 16>();
	diff_aligned_storage<64, 64>();
	diff_aligned_storage<100, 8>();
	diff_aligned_storage<128, 128>();
	diff_aligned_storage<256, 256>();

	/* 10.9 条件选择 / integral_constant / enable_if / conditional */
	{
		++g_checks;
		if (!std::is_same<
		        std::integral_constant<int, 7>::value_type,
		        cxx14::integral_constant<int, 7>::value_type>::value)
			report_type("integral_constant::value_type", "int7");
		++g_checks;
		if (std::integral_constant<int, 7>::value
		    != cxx14::integral_constant<int, 7>::value)
			report_value("integral_constant::value", "int7", true, false);
		/* C++14 起 integral_constant 可调用 */
		++g_checks;
		if (std::integral_constant<int, 7>()() != cxx14::integral_constant<int, 7>()())
			report_value("integral_constant::operator()", "int7", true, false);
		++g_checks;
		if (std::integral_constant<bool, false>::value
		    != cxx14::integral_constant<bool, false>::value)
			report_value("integral_constant::value", "boolfalse", true, false);

		++g_checks;
		if (!std::is_same<std::enable_if<true, int>::type,
		                  cxx14::enable_if<true, int>::type>::value)
			report_type("enable_if<true,int>::type", "enable_if");
		++g_checks;
		if (!std::is_same<std::conditional<true, int, long>::type,
		                  cxx14::conditional<true, int, long>::type>::value)
			report_type("conditional<true>", "conditional");
		++g_checks;
		if (!std::is_same<std::conditional<false, int, long>::type,
		                  cxx14::conditional<false, int, long>::type>::value)
			report_type("conditional<false>", "conditional");
	}

#if __cplusplus > 201402L
	/* 10.10 C++17 逻辑运算（本库为 1~5 元定长模拟） */
	++g_checks;
	if ((bool)std::conjunction<std::true_type>::value
	    != (bool)cxx14::conjunction<cxx14::true_type>::value)
		report_value("conjunction", "1arg", true, false);
	++g_checks;
	if ((bool)std::conjunction<std::true_type, std::false_type>::value
	    != (bool)cxx14::conjunction<cxx14::true_type,
	                               cxx14::false_type>::value)
		report_value("conjunction", "2arg", true, false);
	++g_checks;
	if ((bool)std::conjunction<std::true_type, std::true_type,
	                           std::true_type>::value
	    != (bool)cxx14::conjunction<cxx14::true_type, cxx14::true_type,
	                               cxx14::true_type>::value)
		report_value("conjunction", "3arg", true, false);
	++g_checks;
	if ((bool)std::disjunction<std::false_type, std::true_type>::value
	    != (bool)cxx14::disjunction<cxx14::false_type,
	                                cxx14::true_type>::value)
		report_value("disjunction", "2arg", true, false);
	++g_checks;
	if ((bool)std::negation<std::true_type>::value
	    != (bool)cxx14::negation<cxx14::true_type>::value)
		report_value("negation", "true", true, false);
	/* bool_constant 身份（C++17 起 std 才提供） */
	++g_checks;
	if (!std::is_same<std::bool_constant<true>,
	                  std::integral_constant<bool, true> >::value)
		report_type("std::bool_constant sanity", "bool_constant");
#endif

	/* 10.11 汇总 */
	std::printf("\n差分统计：checks=%d mismatch=%d known=%d\n", g_checks,
	            g_mismatch, g_known);
	return g_mismatch == 0 ? 0 : 1;
}
