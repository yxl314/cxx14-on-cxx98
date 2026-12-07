// ===========================================================================
// atomic_types_test.cpp —— atomic 模块类型面契约（[atomics.types.generic]）
//
// 覆盖：36 个 atomic_* 类型别名指向正确特化；value_type/difference_type；
//       10 个 ATOMIC_*_LOCK_FREE 宏存在且取值合法；is_lock_free() 与宏的
//       "宏=2 ⇒ true / 宏=0 ⇒ false" 一致性（BUG-atomic-002 回归），含
//       -m32 下 atomic<long long> 场景（该 TU 在 -m32 构建即验证）；
//       atomic<T>/atomic_flag 的默认构造零初始化（本库文档化差异 B 类）；
//       operator= / 转换运算符返回值语义；sizeof 基本布局。
// 黑盒：只 include <cxx14/atomic/atomic.hpp>。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

#include <climits>
#include <cstddef>

/* P2-2（task-17 修复回归）：C++14 [atomics.types.generic] 要求
 * `atomic<T>`（含 atomic_flag）是 trivially destructible。实现已删除全部
 * 用户定义空析构（改隐式析构）→ 本 TU 以编译器内建做编译期断言：
 *   * 断言失败 = 头文件里重新引入了用户定义析构（数组负长度编译错误）；
 *   * GCC 与 Clang>=4 的 C++98 模式均支持对应内建（MSVC 走 _Interlocked* 后端，
 *     由 win11 矩阵的 std::is_trivially_destructible 用例覆盖）。
 *
 * centos6 矩阵（task-49/56/57）：clang 3.4.2 **没有** `__is_trivially_destructible`
 * 内建（实测 `clang++ -std=c++98` 报 "expected '(' for function-style cast or
 * type construction"），该编译器下**明确 SKIP 本编译期断言**（不是放行语义：
 * 原子实现本身仍由 gcc4.4.7/clang>=4/MSVC 矩阵的同一断言语义锁定）；
 * 仅在 clang<4 无该内建时跳过，其余编译器保持断言。 */
#if defined(__clang__) && __clang_major__ >= 4
typedef char atomic_require_trivially_destructible
    [__is_trivially_destructible(cxx14::atomic_int)
             && __is_trivially_destructible(cxx14::atomic_flag)
             && __is_trivially_destructible(cxx14::atomic<void *>)
         ? 1
         : -1];
#elif defined(__GNUC__) && !defined(__clang__)
typedef char atomic_require_trivially_destructible
    [__has_trivial_destructor(cxx14::atomic_int)
             && __has_trivial_destructor(cxx14::atomic_flag)
             && __has_trivial_destructor(cxx14::atomic<void *>)
         ? 1
         : -1];
#endif

namespace
{

/* ---------------------------------------------------------------------------
 * 别名指向校验：每个 want_* 只接受一种 atomic<底座类型> 指针。
 * 别名映射错误（如 atomic_int 指向 atomic<long>）会在编译期直接失败。
 * 对 C++98 无拼写的 long long / intmax_t，经别名自身的 value_type 取底座
 * 类型（不引入 detail 名字）。
 * ------------------------------------------------------------------------- */
void want_bool(cxx14::atomic<bool> *) {}
void want_char(cxx14::atomic<char> *) {}
void want_schar(cxx14::atomic<signed char> *) {}
void want_uchar(cxx14::atomic<unsigned char> *) {}
void want_short(cxx14::atomic<short> *) {}
void want_ushort(cxx14::atomic<unsigned short> *) {}
void want_int(cxx14::atomic<int> *) {}
void want_uint(cxx14::atomic<unsigned int> *) {}
void want_long(cxx14::atomic<long> *) {}
void want_ulong(cxx14::atomic<unsigned long> *) {}
void want_llong(cxx14::atomic<cxx14::atomic_llong::value_type> *) {}
void want_ullong(cxx14::atomic<cxx14::atomic_ullong::value_type> *) {}
void want_wchar(cxx14::atomic<wchar_t> *) {}

void want_least8(cxx14::atomic<cxx14::int_least8_t> *) {}
void want_uleast8(cxx14::atomic<cxx14::uint_least8_t> *) {}
void want_least16(cxx14::atomic<cxx14::int_least16_t> *) {}
void want_uleast16(cxx14::atomic<cxx14::uint_least16_t> *) {}
void want_least32(cxx14::atomic<cxx14::int_least32_t> *) {}
void want_uleast32(cxx14::atomic<cxx14::uint_least32_t> *) {}
void want_least64(cxx14::atomic<cxx14::int_least64_t> *) {}
void want_uleast64(cxx14::atomic<cxx14::uint_least64_t> *) {}

void want_fast8(cxx14::atomic<cxx14::int_fast8_t> *) {}
void want_ufast8(cxx14::atomic<cxx14::uint_fast8_t> *) {}
void want_fast16(cxx14::atomic<cxx14::int_fast16_t> *) {}
void want_ufast16(cxx14::atomic<cxx14::uint_fast16_t> *) {}
void want_fast32(cxx14::atomic<cxx14::int_fast32_t> *) {}
void want_ufast32(cxx14::atomic<cxx14::uint_fast32_t> *) {}
void want_fast64(cxx14::atomic<cxx14::int_fast64_t> *) {}
void want_ufast64(cxx14::atomic<cxx14::uint_fast64_t> *) {}

void want_intptr(cxx14::atomic<cxx14::intptr_t> *) {}
void want_uintptr(cxx14::atomic<cxx14::uintptr_t> *) {}
void want_size(cxx14::atomic< ::std::size_t> *) {}
void want_ptrdiff(cxx14::atomic< ::std::ptrdiff_t> *) {}
void want_intmax(cxx14::atomic<cxx14::atomic_intmax_t::value_type> *) {}
void want_uintmax(cxx14::atomic<cxx14::atomic_uintmax_t::value_type> *) {}

/* 底座类型精确性辅助：value_type/difference_type 必须能绑定到期望底座。 */
void want_int_type(int) {}
void want_ptrdiff_type(::std::ptrdiff_t) {}

/* is_lock_free 与 ATOMIC_*_LOCK_FREE 的一致性（[atomics.lockfree] P1/P2）：
 * 宏 = 2（恒无锁）⇒ is_lock_free() 必须 true；宏 = 0（恒有锁）⇒ 必须 false；
 * 宏 = 1（运行时决定）→ 不做方向断言，但仍与 atomic_is_lock_free() 一致。
 * 该断言在 -m32 下对 atomic<long long>（历史 BUG-atomic-002）是本回归点。 */
#define ATOMIC_EXPECT_LOCK_FREE(ATOMIC_TYPE, LF_MACRO)                       \
	do                                                                     \
	{                                                                      \
		ATOMIC_TYPE _a;                                                    \
		const int _lf = _a.is_lock_free() ? 1 : 0;                         \
		const int _free_fn                                                 \
		    = cxx14::atomic_is_lock_free(&_a) ? 1 : 0;                     \
		EXPECT_EQ(_lf, _free_fn);                                          \
		if ((LF_MACRO) == 2)                                               \
		{                                                                  \
			EXPECT_EQ(1, _lf) << "宏=" #LF_MACRO "=2 ⇒ is_lock_free 必须 true"; \
		}                                                                  \
		else if ((LF_MACRO) == 0)                                          \
		{                                                                  \
			EXPECT_EQ(0, _lf) << "宏=" #LF_MACRO "=0 ⇒ is_lock_free 必须 false"; \
		}                                                                  \
	} while (0)

} // namespace

TEST(AtomicTypes, ThirtySixAliasesMapToExpectedSpecializations)
{
	/* [atomics.types.generic] 表 146：C++14 的 37 个别名里本库不提供
	 * atomic_char16_t / atomic_char32_t（C 类，C++98 无对应字符类型），
	 * 其余 36 个必须逐个指向 atomic<底座类型>。 */
	cxx14::atomic_bool a1(true);
	cxx14::atomic_char a2('c');
	cxx14::atomic_schar a3(static_cast<signed char>(-2));
	cxx14::atomic_uchar a4(static_cast<unsigned char>(2));
	cxx14::atomic_short a5(static_cast<short>(3));
	cxx14::atomic_ushort a6(static_cast<unsigned short>(4));
	cxx14::atomic_int a7(5);
	cxx14::atomic_uint a8(6u);
	cxx14::atomic_long a9(7L);
	cxx14::atomic_ulong a10(8UL);
	cxx14::atomic_llong a11(9);
	cxx14::atomic_ullong a12(10u);
	cxx14::atomic_wchar_t a13(L'w');

	cxx14::atomic_int_least8_t b1(1);
	cxx14::atomic_uint_least8_t b2(1u);
	cxx14::atomic_int_least16_t b3(2);
	cxx14::atomic_uint_least16_t b4(2u);
	cxx14::atomic_int_least32_t b5(3);
	cxx14::atomic_uint_least32_t b6(3u);
	cxx14::atomic_int_least64_t b7(4);
	cxx14::atomic_uint_least64_t b8(4u);

	cxx14::atomic_int_fast8_t c1(1);
	cxx14::atomic_uint_fast8_t c2(1u);
	cxx14::atomic_int_fast16_t c3(2);
	cxx14::atomic_uint_fast16_t c4(2u);
	cxx14::atomic_int_fast32_t c5(3);
	cxx14::atomic_uint_fast32_t c6(3u);
	cxx14::atomic_int_fast64_t c7(4);
	cxx14::atomic_uint_fast64_t c8(4u);

	cxx14::atomic_intptr_t d1(0);
	cxx14::atomic_uintptr_t d2(0u);
	cxx14::atomic_size_t d3(0u);
	cxx14::atomic_ptrdiff_t d4(0);
	cxx14::atomic_intmax_t d5(0);
	cxx14::atomic_uintmax_t d6(0u);

	want_bool(&a1);
	want_char(&a2);
	want_schar(&a3);
	want_uchar(&a4);
	want_short(&a5);
	want_ushort(&a6);
	want_int(&a7);
	want_uint(&a8);
	want_long(&a9);
	want_ulong(&a10);
	want_llong(&a11);
	want_ullong(&a12);
	want_wchar(&a13);

	want_least8(&b1);
	want_uleast8(&b2);
	want_least16(&b3);
	want_uleast16(&b4);
	want_least32(&b5);
	want_uleast32(&b6);
	want_least64(&b7);
	want_uleast64(&b8);

	want_fast8(&c1);
	want_ufast8(&c2);
	want_fast16(&c3);
	want_ufast16(&c4);
	want_fast32(&c5);
	want_ufast32(&c6);
	want_fast64(&c7);
	want_ufast64(&c8);

	want_intptr(&d1);
	want_uintptr(&d2);
	want_size(&d3);
	want_ptrdiff(&d4);
	want_intmax(&d5);
	want_uintmax(&d6);

	/* 别名实例可正常读写（构造/赋值/取值入口真实可用）。 */
	EXPECT_EQ(10u, static_cast<unsigned>(a12.load()));
	EXPECT_EQ(4, static_cast<int>(c7.load()));
	EXPECT_EQ(0, static_cast<int>(d5.load()));
}

TEST(AtomicTypes, ValueTypeAndDifferenceType)
{
	/* 整型特化：value_type = 整型底座，difference_type 与 value_type 同型
	 * （本库兼容成员，[atomics.types.generic] C++17 才标准化的旧公开面）。 */
	want_int_type(cxx14::atomic_int::value_type());
	want_int_type(cxx14::atomic_int::difference_type());
	want_ptrdiff_type(cxx14::atomic<int *>::difference_type());

	cxx14::atomic_int::value_type v = 42;
	EXPECT_EQ(42, v);
	cxx14::atomic_int::difference_type d = -3;
	EXPECT_EQ(-3, d);

	/* 指针特化：value_type = T*，difference_type = ptrdiff_t。 */
	cxx14::atomic<int *>::value_type p = 0;
	EXPECT_TRUE(p == 0);
	cxx14::atomic<int *>::difference_type pd = 2;
	EXPECT_EQ(2, pd);

	/* bool 特化：value_type = bool（[atomics.types.generic]）。 */
	cxx14::atomic<bool>::value_type bv = true;
	EXPECT_TRUE(bv);
}

TEST(AtomicTypes, LockFreeMacrosAreDefinedAndLegal)
{
	/* [atomics.lockfree]：每个宏取值 ∈ {0,1,2}；全部 10 个宏都必须存在
	 * （char16_t/char32_t 别名虽 C 类不提供，但标准宏仍应提供——本库保留）。 */
	const int macros[] = {
	    ATOMIC_BOOL_LOCK_FREE,  ATOMIC_CHAR_LOCK_FREE,
	    ATOMIC_CHAR16_T_LOCK_FREE, ATOMIC_CHAR32_T_LOCK_FREE,
	    ATOMIC_WCHAR_T_LOCK_FREE, ATOMIC_SHORT_LOCK_FREE,
	    ATOMIC_INT_LOCK_FREE,   ATOMIC_LONG_LOCK_FREE,
	    ATOMIC_LLONG_LOCK_FREE, ATOMIC_POINTER_LOCK_FREE};
	const int count = static_cast<int>(sizeof(macros) / sizeof(macros[0]));
	ASSERT_EQ(10, count);
	for (int i = 0; i < count; ++i)
	{
		EXPECT_GE(macros[i], 0) << "macro #" << i;
		EXPECT_LE(macros[i], 2) << "macro #" << i;
	}
}

TEST(AtomicTypes, IsLockFreeConsistentWithMacros)
{
	ATOMIC_EXPECT_LOCK_FREE(cxx14::atomic<bool>, ATOMIC_BOOL_LOCK_FREE);
	ATOMIC_EXPECT_LOCK_FREE(cxx14::atomic<char>, ATOMIC_CHAR_LOCK_FREE);
	ATOMIC_EXPECT_LOCK_FREE(cxx14::atomic<wchar_t>, ATOMIC_WCHAR_T_LOCK_FREE);
	ATOMIC_EXPECT_LOCK_FREE(cxx14::atomic<short>, ATOMIC_SHORT_LOCK_FREE);
	ATOMIC_EXPECT_LOCK_FREE(cxx14::atomic<int>, ATOMIC_INT_LOCK_FREE);
	ATOMIC_EXPECT_LOCK_FREE(cxx14::atomic<long>, ATOMIC_LONG_LOCK_FREE);
	ATOMIC_EXPECT_LOCK_FREE(cxx14::atomic<cxx14::atomic_llong::value_type>,
	                       ATOMIC_LLONG_LOCK_FREE);
	ATOMIC_EXPECT_LOCK_FREE(cxx14::atomic<int *>, ATOMIC_POINTER_LOCK_FREE);
}

TEST(AtomicTypes, DefaultConstructionGivesDeterministicValue)
{
	/* 本库文档化差异（B 类）：C++14 的 atomic<T> 默认构造不初始化
	 * （[atomics.types.operations] 要求 atomic_init/ATOMIC_VAR_INIT），
	 * cxx14 默认构造值初始化 → 整型 0 / bool false / 指针空 /
	 * atomic_flag 已 clear。这里锁定该差异，避免"未初始化内存"错误依赖。 */
	cxx14::atomic<int> i;
	EXPECT_EQ(0, i.load());
	cxx14::atomic<unsigned long> ul;
	EXPECT_EQ(0UL, ul.load());
	cxx14::atomic<bool> b;
	EXPECT_FALSE(b.load());
	cxx14::atomic<int *> p;
	EXPECT_TRUE(p.load() == 0);
	cxx14::atomic_flag f;
	EXPECT_FALSE(f.test_and_set()); /* 默认即 clear（文档化差异 B 类） */
	f.clear();
	EXPECT_FALSE(f.test_and_set());
}

TEST(AtomicTypes, BasicLayoutAndSizeRelations)
{
	/* [atomics.types.generic]：atomic<T> 是标准布局类型，尺寸不小于底座；
	 * 本库为单成员实现，整型/指针特化的尺寸与底座一致（可移植性检查点）。 */
	EXPECT_EQ(sizeof(int), sizeof(cxx14::atomic<int>));
	EXPECT_EQ(sizeof(long), sizeof(cxx14::atomic<long>));
	EXPECT_EQ(sizeof(void *), sizeof(cxx14::atomic<void *>));
	EXPECT_EQ(sizeof(bool), sizeof(cxx14::atomic<bool>));
	typedef ::std::size_t atomic_size_type;
	EXPECT_GE(sizeof(cxx14::atomic_flag), static_cast<atomic_size_type>(1));
	EXPECT_EQ(sizeof(cxx14::atomic_llong),
	          sizeof(cxx14::atomic_llong::value_type));
}

TEST(AtomicTypes, AssignmentAndConversionOperators)
{
	cxx14::atomic<int> a(1);
	const int stored = (a = 7); /* operator= 返回写入值（C++14 返回 T） */
	EXPECT_EQ(7, stored);
	EXPECT_EQ(7, a.load());
	EXPECT_EQ(7, static_cast<int>(a)); /* operator T() */

	cxx14::atomic<bool> b(false);
	const bool bs = (b = true);
	EXPECT_TRUE(bs);
	EXPECT_TRUE(static_cast<bool>(b));

	int x = 3;
	cxx14::atomic<int *> p(0);
	cxx14::atomic<int *>::value_type old = p.exchange(&x);
	EXPECT_TRUE(old == 0);
	EXPECT_TRUE(static_cast<int *>(p) == &x);
	int *stored_p = (p = 0);
	EXPECT_TRUE(stored_p == 0);
	EXPECT_TRUE(p.load() == 0);
}
