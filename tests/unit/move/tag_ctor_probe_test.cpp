/* ===========================================================================
 * move 模块回归测试：tag 移动构造探测（A-R5-MOVE-001）
 *
 * 缺陷（clang 专有）：has_tag_ctor 旧实现用 sizeof 表达式探针
 * `U(*(tag<U>*)0)` 判断“T 是否可由 tag<T> 构造”。探针里的**访问检查**不在
 * SFINAE 的直接上下文，clang 严格按标准报硬错误（g++ 折叠成替换失败，故
 * g++ 上碰巧通过）。结果：“私有 tag 构造 + 公有拷贝构造”的本可拷贝搬移类型
 * 在 clang 上整段代码编不过。
 *
 * 修复：探测器改为 __is_constructible(T, const tag<T>&) 内建优先（访问检查由
 * 编译器完成，私有构造判 0 且不产生硬错误），无该内建的老编译器保留原表达式
 * 探针。本测试即修复的回归锁定：**本 TU 在 clang 上也必须编译通过**（修复前
 * clang 在“私有 tag 构造”类型的 trait 实例化处直接硬错误）。
 *
 * 覆盖契约：
 *   - 回归三项：公开 tag 构造 = 1、纯拷贝类 = 0、非类 int = 0（与修复前逐值
 *     一致，防止内建替换改变探测语义）；
 *   - 私有 / 受保护 tag 构造不是类外可用的移动入口：判 0，且“私有 tag +
 *     公有拷贝”类型经拷贝回退正常搬移（源对象不被搬空、恰好一次拷贝）；
 *   - 公开 tag 构造仍判 1：move-only 类型（公有 tag + 私有拷贝）可经 tag 移动
 *     搬空源；move_traits 的公开申报位 nothrow_move 随之判 1；
 *   - 私有 tag + 私有拷贝（既不可移动也不可拷贝）：trait 判 0，不“放过”该
 *     类型（真正消费会在实例化期以可访问性诊断编译失败，见负向口径）；
 *   - move_if_noexcept 的公开分派形状随 trait 走：无 tag 入口 -> const T&
 *     拷贝回退，有 tag 入口 -> tag<T> 移动分支。
 *
 * 铁律：只 include <cxx14/move/move.hpp>（黑盒；gtest 除外）。
 * =========================================================================== */

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

/* ---------------------------------------------------------------------------
 * 「私有/受保护 tag 构造」探针的能力门（B 类边界，见 move.hpp has_tag_ctor 注释）
 *
 *   - 有 __is_constructible 内建（CXX14_TT_CONSTRUCTIBLE：MSVC / GCC 10+ /
 *     Clang 21）：访问检查由编译器完成，私有/受保护构造判 0 且**无硬错误**；
 *   - GCC 4.8–9（无内建，走表达式探针）：实测把访问错误折叠为替换失败
 *     （g++4.8.5 / g++5.4 实跑 PASS）；
 *   - g++4.4.7 与 clang 3.4/3.8（无内建，走表达式探针）：访问检查不在 SFINAE
 *     直接上下文 → **硬编译错误**（五机矩阵 32 组 BUILD-FAIL 实测）。
 *     这三类编译器上无法实例化“私有/受保护 tag 构造”的探针类型，相关用例按
 *     本宏条件编译；可探测的公开 tag/纯拷贝语义由其余用例与 #else 分支锁定。
 * ------------------------------------------------------------------------- */
#if defined(CXX14_TT_CONSTRUCTIBLE) \
	|| (defined(__GNUC__) && !defined(__clang__) \
	    && (__GNUC__ >= 5 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 8)))
#define CXX14_TEST_HAS_TAG_CTOR_ACCESS_PROBE 1
#endif

namespace
{

/* 公开 tag 移动构造 + 公开拷贝构造（正常可移动类型）。 */
struct PublicTag
{
	int v;

	PublicTag() : v(0) {}
	explicit PublicTag(int x) : v(x) {}
	explicit PublicTag(const cxx14::tag<PublicTag> &o) : v(o.get().v)
	{
		o.get().v = -1;
	}
	PublicTag &operator=(const cxx14::tag<PublicTag> &o)
	{
		v = o.get().v;
		o.get().v = -1;
		return *this;
	}
};

/* 纯拷贝类型（无 tag 构造）。 */
struct PlainCopy
{
	int v;

	PlainCopy() : v(0) {}
	PlainCopy(const PlainCopy &o) : v(o.v) {}
	PlainCopy &operator=(const PlainCopy &o)
	{
		v = o.v;
		return *this;
	}
};

/* 缺陷主复现型：**私有** tag 移动构造 + **公有**拷贝构造。
 * 类外不可经 tag 构造，故应退化为拷贝搬移（修复前 clang 在这里硬错误）。 */
struct PrivateTagPublicCopy
{
	int v;
	int copies;

	PrivateTagPublicCopy() : v(7), copies(0) {}
	PrivateTagPublicCopy(const PrivateTagPublicCopy &o)
		: v(o.v), copies(o.copies + 1)
	{
	}
	PrivateTagPublicCopy &operator=(const PrivateTagPublicCopy &o)
	{
		v = o.v;
		copies = o.copies + 1;
		return *this;
	}

private:
	explicit PrivateTagPublicCopy(const cxx14::tag<PrivateTagPublicCopy> &);
};

/* 受保护的 tag 构造：派生类外同样不是可用的移动入口。 */
struct ProtectedTagPublicCopy
{
	int v;

	ProtectedTagPublicCopy() : v(3) {}
	ProtectedTagPublicCopy(const ProtectedTagPublicCopy &o) : v(o.v) {}

protected:
	explicit ProtectedTagPublicCopy(const cxx14::tag<ProtectedTagPublicCopy> &);
};

/* 既不可移动也不可拷贝：私有 tag + 私有拷贝，trait 必须判 0（不得“放过”）。 */
struct NoCopyNoTag
{
	int v;

	NoCopyNoTag() : v(0) {}

private:
	NoCopyNoTag(const NoCopyNoTag &);
	NoCopyNoTag &operator=(const NoCopyNoTag &);
	explicit NoCopyNoTag(const cxx14::tag<NoCopyNoTag> &);
};

/* move-only：公有 tag 移动构造 + 私有拷贝构造。 */
struct MoveOnlyTag
{
	int v;

	MoveOnlyTag() : v(0) {}
	explicit MoveOnlyTag(int x) : v(x) {}
	explicit MoveOnlyTag(const cxx14::tag<MoveOnlyTag> &o) : v(o.get().v)
	{
		o.get().v = -1;
	}
	MoveOnlyTag &operator=(const cxx14::tag<MoveOnlyTag> &o)
	{
		v = o.get().v;
		o.get().v = -1;
		return *this;
	}

private:
	MoveOnlyTag(const MoveOnlyTag &);
	MoveOnlyTag &operator=(const MoveOnlyTag &);
};

} // namespace

/* ---------------------------------------------------------------------------
 * 回归三项：修复前后逐值一致（1 / 0 / 0）。
 * ------------------------------------------------------------------------- */
TEST(HasTagCtorProbe, PublicTagCtorDetectedAsOne)
{
	EXPECT_EQ(1, (int)cxx14::move_detail::has_tag_ctor<PublicTag>::value);
}

TEST(HasTagCtorProbe, PlainCopyTypeDetectedAsZero)
{
	EXPECT_EQ(0, (int)cxx14::move_detail::has_tag_ctor<PlainCopy>::value);
}

TEST(HasTagCtorProbe, NonClassIntDetectedAsZero)
{
	EXPECT_EQ(0, (int)cxx14::move_detail::has_tag_ctor<int>::value);
}

/* ---------------------------------------------------------------------------
 * 缺陷主回归：私有 tag 构造判 0、不触发硬错误、退化为拷贝搬移。
 * （本 TU 能在 clang 上编过本身就是红色到绿色的证据。）
 * 能力门：g++4.4.7 / clang3.4/3.8 的表达式探针对私有 tag 构造是硬错误（B 类
 * 边界），这三类编译器只做可探测语义的回归（见文件头与本组用例末尾 #else）。
 * ------------------------------------------------------------------------- */
#ifdef CXX14_TEST_HAS_TAG_CTOR_ACCESS_PROBE
TEST(HasTagCtorProbe, PrivateTagCtorIsNotAMoveEntry)
{
	EXPECT_EQ(0, (int)cxx14::move_detail::has_tag_ctor<PrivateTagPublicCopy>::value);
	/* 公开申报位跟随探测结果：拷贝回退不申报 nothrow_move。 */
	EXPECT_EQ(0, (int)cxx14::move_traits<PrivateTagPublicCopy>::nothrow_move);
}

TEST(HasTagCtorProbe, PrivateTagCtorWithPublicCopyFallsBackToCopy)
{
	PrivateTagPublicCopy src;

	cxx14::rvalue<PrivateTagPublicCopy> held(cxx14::move(src));

	/* 拷贝回退：值搬过去了、恰好一次拷贝、源对象仍是有效值（未被搬空）。 */
	EXPECT_EQ(7, held.get().v);
	EXPECT_EQ(1, held.get().copies);
	EXPECT_EQ(7, src.v);
	EXPECT_EQ(0, src.copies);
}

TEST(HasTagCtorProbe, ProtectedTagCtorIsNotAMoveEntry)
{
	EXPECT_EQ(0, (int)cxx14::move_detail::has_tag_ctor<ProtectedTagPublicCopy>::value);
}
#else
/* g++4.4.7 / clang3.4 / clang3.8：表达式探针对私有/受保护 tag 构造是硬错误，
 * 上述三个探针用例与 NoCopyNoTagDetectedAsZero 在该档无法实例化。这里锁定
 * **可探测语义**在该档仍然正确（不是空用例）：无 tag 入口的纯拷贝类型判 0，
 * move_traits 不申报 nothrow_move —— 与修复前逐值一致，防止探针退化。 */
TEST(HasTagCtorProbe, OldToolchainStillRejectsCopyOnlyTypes)
{
	EXPECT_EQ(0, (int)cxx14::move_detail::has_tag_ctor<PlainCopy>::value);
	EXPECT_EQ(0, (int)cxx14::move_traits<PlainCopy>::nothrow_move);
	/* 公开 tag 入口仍正常探测（访问可及，不存在硬错误）。 */
	EXPECT_EQ(1, (int)cxx14::move_detail::has_tag_ctor<PublicTag>::value);
}
#endif

/* ---------------------------------------------------------------------------
 * 探测语义不得变：公开 tag 构造仍判 1，move-only 类型仍可经 tag 搬空。
 * ------------------------------------------------------------------------- */
TEST(HasTagCtorProbe, PublicTagCtorRemainsMoveEntry)
{
	EXPECT_EQ(1, (int)cxx14::move_detail::has_tag_ctor<MoveOnlyTag>::value);
	EXPECT_EQ(1, (int)cxx14::move_traits<MoveOnlyTag>::nothrow_move);

	MoveOnlyTag src(42);
	cxx14::rvalue<MoveOnlyTag> held(cxx14::move(src));

	EXPECT_EQ(42, held.get().v);
	/* 走的是 tag 移动分支：源被搬空（与 C++14 移动语义的可观察结果一致）。 */
	EXPECT_EQ(-1, src.v);
}

/* ---------------------------------------------------------------------------
 * 不得“放过”不可移动类型：私有 tag + 私有拷贝在 trait 层判 0。
 * 真正消费（如 cxx14::rvalue<T> 实例化）仍会因拷贝构造不可访问而编译失败。
 * ------------------------------------------------------------------------- */
#ifdef CXX14_TEST_HAS_TAG_CTOR_ACCESS_PROBE
TEST(HasTagCtorProbe, NoCopyNoTagDetectedAsZero)
{
	EXPECT_EQ(0, (int)cxx14::move_detail::has_tag_ctor<NoCopyNoTag>::value);
	EXPECT_EQ(0, (int)cxx14::move_traits<NoCopyNoTag>::nothrow_move);
}
#endif

/* ---------------------------------------------------------------------------
 * move_if_noexcept 公开分派形状：无 tag 入口 -> const T&（拷贝回退分支），
 * 有 tag 入口 -> tag<T>（移动分支）。两处初始化各自只有对应分支能编过，
 * 编译通过本身即形状断言，运行时再核对取值。
 * ------------------------------------------------------------------------- */
TEST(HasTagCtorProbe, MoveIfNoexceptDispatchMatchesProbe)
{
#ifdef CXX14_TEST_HAS_TAG_CTOR_ACCESS_PROBE
	PrivateTagPublicCopy copy_only;

	/* 分支 1：拷贝回退 -> 结果是 const T&（能绑到 const 引用才编译通过）。 */
	const PrivateTagPublicCopy &as_copy = cxx14::move_if_noexcept(copy_only);
	EXPECT_EQ(&copy_only, &as_copy);
	EXPECT_EQ(7, as_copy.v);
#endif

	MoveOnlyTag move_only(9);

	/* 分支 2：移动 -> 结果是 tag<T>（能 copy-init tag<T> 才编译通过）。
	   该分支不依赖私有访问探针，所有编译器都执行。 */
	cxx14::tag<MoveOnlyTag> as_tag = cxx14::move_if_noexcept(move_only);
	EXPECT_EQ(9, as_tag.get().v);
}
