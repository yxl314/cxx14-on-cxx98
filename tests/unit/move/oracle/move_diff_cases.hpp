/* ===========================================================================
 * move 模块双标准 oracle 差分：共享类型与用例表声明（task-56）
 *
 * 同一张用例表由两侧分别编译：
 *   - move_diff_test.cpp        （-std=c++98，被测 cxx14::move/swap/exchange）；
 *   - oracle/move_diff_stdref.cpp（-std=c++14，参考 std::move/swap/exchange）。
 *
 * 【纯 C++98 口径】cxx14 库本体只支持 C++98 单一标准，库头不存在语言标准分支；
 * 本文件里的两套“移动协议”只是 **oracle 差分装置**：
 *   - 被测侧（move_diff_test.cpp，不定义 MV_ORACLE_USE_STD）实现 cxx14::tag
 *     移动载体协议；
 *   - 参考侧（move_diff_stdref.cpp）实现 std 右值引用移动协议。
 * 选侧**只由 oracle 自身的编译模式决定**：参考侧 TU 以 -std=c++14 编译并显式
 * 定义 MV_ORACLE_USE_STD=1，不读取编译器版本宏，也不影响库头语义；两侧的
 * “可观察语义”必须一致（本文件即两套协议的对照实现，仅作差分装置的参照物，
 * 不参与被测实现）。
 * =========================================================================== */

#ifndef CXX14_TEST_MOVE_DIFF_CASES_HPP
#define CXX14_TEST_MOVE_DIFF_CASES_HPP 1

#include <cstddef>

/* 语言侧判定（task-154）：不能用编译器标准版本宏 —— MSVC 在 `/std:c++14` 下
 * 该宏仍可能报 199711L（除非 /Zc:...），会让参考侧（C++14 std）误走 C++98
 * 分支并引用 cxx14::tag。改由参考侧 TU 显式定义 MV_ORACLE_USE_STD 标识 C++14
 * 侧（仅 oracle 自身编译模式门控，不依赖编译器版本宏，库头无此分支）。 */
#if defined(MV_ORACLE_USE_STD)
# define MV_ORACLE_CXX14_SIDE 1
#else
# define MV_ORACLE_CXX14_SIDE 0
#endif

#if MV_ORACLE_CXX14_SIDE
#include <utility>
#else
#include <cxx14/move/move.hpp>
#endif

/* 用例表条目（两侧同名同序，值逐项比对）。 */
struct MV_DIFF_CASE
{
	const char *name;
	long (*run)(long *aux);
	int check;
};

/* ---------------------------------------------------------------------------
 * 计数设施（inline 函数内 static：C++98 ODR 合规，链接后全程序共用）。
 * ------------------------------------------------------------------------- */
inline int &mv_copy_count()
{
	static int n = 0;
	return n;
}

inline int &mv_move_count()
{
	static int n = 0;
	return n;
}

inline void mv_reset_counts()
{
	mv_copy_count() = 0;
	mv_move_count() = 0;
}

/* tag/右值可移动类型：资源在堆上，便于同时观察“拷贝/移动次数”与搬空状态。 */
struct MV_TagType
{
	int v;
	int *heap;

	explicit MV_TagType(int x) : v(x), heap(new int(x)) {}

	MV_TagType(const MV_TagType &o) : v(o.v), heap(new int(*o.heap)) { ++mv_copy_count(); }

#if MV_ORACLE_CXX14_SIDE
	MV_TagType(MV_TagType &&o) noexcept : v(o.v), heap(o.heap)
	{
		++mv_move_count();
		o.v = -1;
		o.heap = 0;
	}
	MV_TagType &operator=(MV_TagType &&o) noexcept
	{
		++mv_move_count();
		v = o.v;
		delete heap;
		heap = o.heap;
		o.v = -1;
		o.heap = 0;
		return *this;
	}
#else
	MV_TagType(const cxx14::tag<MV_TagType> &o) : v(o.get().v), heap(o.get().heap)
	{
		++mv_move_count();
		o.get().v = -1;
		o.get().heap = 0;
	}
	MV_TagType &operator=(const cxx14::tag<MV_TagType> &o)
	{
		++mv_move_count();
		v = o.get().v;
		delete heap;
		heap = o.get().heap;
		o.get().v = -1;
		o.get().heap = 0;
		return *this;
	}
#endif

	MV_TagType &operator=(const MV_TagType &o)
	{
		++mv_copy_count();
		v = o.v;
		delete heap;
		heap = o.heap ? new int(*o.heap) : 0;
		return *this;
	}

	~MV_TagType() { delete heap; }
};

/* 纯拷贝类型（无移动入口）：两侧都只有拷贝构造/赋值。 */
struct MV_CopyType
{
	int v;

	explicit MV_CopyType(int x) : v(x) {}
	MV_CopyType(const MV_CopyType &o) : v(o.v) { ++mv_copy_count(); }
	MV_CopyType &operator=(const MV_CopyType &o)
	{
		++mv_copy_count();
		v = o.v;
		return *this;
	}
};

/* move-only 类型：C++14 侧有移动入口，C++98 侧有 tag 移动入口，拷贝私有。 */
struct MV_MoveOnly
{
	int v;

	explicit MV_MoveOnly(int x) : v(x) {}

#if MV_ORACLE_CXX14_SIDE
	MV_MoveOnly(MV_MoveOnly &&o) noexcept : v(o.v)
	{
		++mv_move_count();
		o.v = -1;
	}
	MV_MoveOnly &operator=(MV_MoveOnly &&o) noexcept
	{
		++mv_move_count();
		v = o.v;
		o.v = -1;
		return *this;
	}
#else
	MV_MoveOnly(const cxx14::tag<MV_MoveOnly> &o) : v(o.get().v)
	{
		++mv_move_count();
		o.get().v = -1;
	}
	MV_MoveOnly &operator=(const cxx14::tag<MV_MoveOnly> &o)
	{
		++mv_move_count();
		v = o.get().v;
		o.get().v = -1;
		return *this;
	}
#endif

private:
	MV_MoveOnly(const MV_MoveOnly &);
	MV_MoveOnly &operator=(const MV_MoveOnly &);
};

union MV_Union
{
	int i;
	float f;
};

inline int mv_demo_function() { return 7; }

enum MV_Enum
{
	mv_enum_a = 4,
	mv_enum_b = 9
};

#endif // CXX14_TEST_MOVE_DIFF_CASES_HPP
