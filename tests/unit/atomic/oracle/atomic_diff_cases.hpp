/* ===========================================================================
 * atomic 模块双标准 oracle 差分：共享用例表（task-53）
 *
 * 同一张用例表两侧分别编译：
 *   - atomic_diff_test.cpp        （-std=c++98，被测 cxx14::atomic）
 *   - oracle/atomic_diff_stdref.cpp（-std=c++14，参考 std::atomic）
 *
 * 【纯 C++98 口径】cxx14 库本体只支持 C++98 单一标准，库头不存在语言标准分支；
 * 本文件只是 **oracle 差分装置**：类型别名与命名空间按 ATOMIC_ORACLE_USE_STD
 * 选侧——参考侧 TU 以 -std=c++14 编译并显式定义该宏（std::atomic），被测 TU
 * 不定义（cxx14::atomic，纯 C++98）；不读取编译器版本宏，不改变库语义。
 * 两侧"可观察值"必须一致。
 * 单序政策：本库只有 seq_cst，用例只使用标准非 explicit 接口（两侧都有）。
 * 已知差异**不进入**本表：①默认构造零初始化（std 侧未初始化，用例全部显式
 * 初始化）；②原子 flag 默认状态（std 需 ATOMIC_FLAG_INIT，用例先 clear()）；
 * ③std 的 memory_order/explicit 接口本库 C 类不提供（负向用例固化）。
 * 两侧期望值由运行期对拍：表项名/顺序/check 写死，rtn/aux 逐项比较。
 * =========================================================================== */
#ifndef CXX14_TESTS_ATOMIC_DIFF_CASES_HPP
#define CXX14_TESTS_ATOMIC_DIFF_CASES_HPP 1

/* task-163（ODR 卫生）：**用例函数**改 static inline（TU 内链接）。两侧 TU 以不同
 * 侧别名（cxx14/std、ct:: 等）实例化同一头 → 用例函数同名不同体，全局 inline
 * 违反 ODR 且判定受链接顺序/内联影响（tuple_core 同模式）。**本文件内的共享
 * 计数/辅助设施保持 inline**（同名同体、函数内 static 跨 TU 共用是设计语义），
 * 不在此列；避免把「共用计数」误改成每 TU 一份。*/

/* 侧选择仅由 oracle 自身的编译模式决定（不读编译器版本宏）：参考侧 TU 以
 * -std=c++14 编译并显式定义 ATOMIC_ORACLE_USE_STD=1；被测 TU（-std=c++98）
 * 不定义 → 走 cxx14::atomic。库本体纯 C++98，本文件仅差分装置。 */
#if defined(ATOMIC_ORACLE_USE_STD)
#include <atomic>
#include <climits>
#include <cstddef>
#define ATOMIC_NS std
typedef std::atomic<int> ATOMIC_DIFF_INT;
typedef std::atomic<unsigned int> ATOMIC_DIFF_UINT;
typedef std::atomic<bool> ATOMIC_DIFF_BOOL;
typedef std::atomic<int *> ATOMIC_DIFF_PTR;
typedef std::atomic<long long> ATOMIC_DIFF_LL;
typedef long long ATOMIC_DIFF_LLTYPE;
typedef std::atomic_flag ATOMIC_DIFF_FLAG;
#else
#include <cxx14/atomic/atomic.hpp>
#include <climits>
#include <cstddef>
#define ATOMIC_NS cxx14
typedef cxx14::atomic<int> ATOMIC_DIFF_INT;
typedef cxx14::atomic<unsigned int> ATOMIC_DIFF_UINT;
typedef cxx14::atomic<bool> ATOMIC_DIFF_BOOL;
typedef cxx14::atomic<int *> ATOMIC_DIFF_PTR;
typedef cxx14::atomic<cxx14::atomic_llong::value_type> ATOMIC_DIFF_LL;
typedef cxx14::atomic_llong::value_type ATOMIC_DIFF_LLTYPE;
typedef cxx14::atomic_flag ATOMIC_DIFF_FLAG;
#endif

/* 用例条目：run 返回主值，aux 输出附加观测值。
 * check / aux_check 为写死的期望（防两侧同时漂移）；平台相关量的 aux_check
 * 用 dynamic 哨兵标记（只做双侧对拍，不写死数值，见契约 §2 口径说明）。 */
#define ATOMIC_DIFF_AUX_DYNAMIC 0x7FFFFFFFL
/* 后端相关量（is_lock_free 等）：std 与 cxx14 允许不同（B3/B4 后端边界），
 * 只做本地一致性断言，不跨实现比较 aux。 */
#define ATOMIC_DIFF_AUX_BACKEND_DEPENDENT (-1L)

struct ATOMIC_DIFF_CASE
{
	const char *name;
	long (*run)(long *aux);
	long check;
	long aux_check;
};

/* 有符号 long long 的极值（不写 long long 字面量，跨标准/编译器可移植）。 */
static inline ATOMIC_DIFF_LLTYPE atomic_diff_ll_max()
{
	typedef ATOMIC_DIFF_LLTYPE T;
	return static_cast<T>(~static_cast<T>(0) >> 1);
}

static inline ATOMIC_DIFF_LLTYPE atomic_diff_ll_min()
{
	typedef ATOMIC_DIFF_LLTYPE T;
	return static_cast<T>(~atomic_diff_ll_max());
}

/* ---------------- 用例实现（两侧共用同一份源码文本） ---------------- */

/* 表项：X(名字, 期望返回值, 期望 aux；dynamic = 只双侧对拍) */
#define ATOMIC_DIFF_CASE_LIST(X)                                             \
	X(int_store_load, 7L, 1L)                                                \
	X(int_exchange, 9L, 5L)                                                  \
	X(int_assign_and_conversion, 4L, 4L)                                     \
	X(int_fetch_ops, 3L, 64L)                                                \
	X(int_prefix_postfix_wrap, INT_MAX, -2L)                                 \
	X(int_compound_assign_wrap, -1L, -1L)                                    \
	X(int_cas_success, 1000009L, 5L)                                         \
	X(int_cas_failure, 5L, 5L)                                               \
	X(int_cas_free_functions, 1000006L, 5L)                                  \
	X(int_free_load_store_exchange, 8003L, 8L)                               \
	X(bool_ops, 1L, 111L)                                                    \
	X(pointer_fetch_add_sub, 1L, 10L)                                        \
	X(pointer_incdec_compound, 1L, 1111L)                                    \
	X(pointer_cas, 1L, 1L)                                                   \
	X(flag_ops, 0L, 10L)                                                     \
	X(wide_ll_fetch_and_wrap, 1L, 1L)                                        \
	X(is_lock_free, 1L, ATOMIC_DIFF_AUX_BACKEND_DEPENDENT)                             \
	X(seq_cst_single_thread_order, 3L, 1223L)

#define ATOMIC_DIFF_DEFINE(__nm, __rtn, __aux)                               \
	static inline long atomic_diff_##__nm(long *aux);

ATOMIC_DIFF_CASE_LIST(ATOMIC_DIFF_DEFINE)
#undef ATOMIC_DIFF_DEFINE

/* 用例体：放入共享 .hpp 末尾（两侧各自 include 一次）。 */
static inline long atomic_diff_int_store_load(long *aux)
{
	ATOMIC_DIFF_INT a(5);
	a.store(7);
	*aux = 1;
	return a.load();
}

static inline long atomic_diff_int_exchange(long *aux)
{
	ATOMIC_DIFF_INT a(5);
	const int old = a.exchange(9);
	*aux = old;
	return a.load();
}

static inline long atomic_diff_int_assign_and_conversion(long *aux)
{
	ATOMIC_DIFF_INT a(1);
	const int assigned = (a = 4);
	const int converted = static_cast<int>(a);
	*aux = converted;
	return assigned;
}

static inline long atomic_diff_int_fetch_ops(long *aux)
{
	ATOMIC_DIFF_INT a(10);
	const int r1 = a.fetch_add(5);
	const int r2 = a.fetch_sub(3);
	const int r3 = a.fetch_or(3);
	const int r4 = a.fetch_and(12);
	const int r5 = a.fetch_xor(15);
	*aux = r1 + r2 + r3 + r4 + r5;
	return a.load();
}

static inline long atomic_diff_int_prefix_postfix_wrap(long *aux)
{
	ATOMIC_DIFF_INT a(INT_MAX);
	const int r1 = ++a;
	ATOMIC_DIFF_INT b(INT_MIN);
	const int r2 = --b;
	a.store(INT_MAX);
	const int r3 = a++;
	*aux = r1 + r2 + r3 + a.load();
	return b.load();
}

static inline long atomic_diff_int_compound_assign_wrap(long *aux)
{
	ATOMIC_DIFF_INT a(INT_MAX - 2);
	const int r1 = (a += 10);
	ATOMIC_DIFF_INT b(INT_MIN + 2);
	const int r2 = (b -= 10);
	*aux = r1 + r2;
	return a.load() + b.load();
}

static inline long atomic_diff_int_cas_success(long *aux)
{
	ATOMIC_DIFF_INT a(5);
	int expected = 5;
	const bool ok = a.compare_exchange_strong(expected, 9);
	*aux = expected;
	return ((ok ? 1 : 0) * 1000000) + a.load();
}

static inline long atomic_diff_int_cas_failure(long *aux)
{
	ATOMIC_DIFF_INT a(5);
	int expected = 4;
	const bool ok = a.compare_exchange_strong(expected, 9);
	*aux = expected;
	return ((ok ? 1 : 0) * 1000000) + a.load();
}

static inline long atomic_diff_int_cas_free_functions(long *aux)
{
	ATOMIC_DIFF_INT a(5);
	int expected = 5;
	const bool ok1 = ATOMIC_NS::atomic_compare_exchange_weak(&a, &expected, 6);
	*aux = expected;
	int expected2 = 5;
	const bool ok2 = ATOMIC_NS::atomic_compare_exchange_strong(&a, &expected2, 7);
	return ((ok1 ? 1 : 0) * 1000000) + ((ok2 ? 1 : 0) * 10000) + a.load();
}

static inline long atomic_diff_int_free_load_store_exchange(long *aux)
{
	ATOMIC_DIFF_INT a(1);
	ATOMIC_NS::atomic_store(&a, 8);
	const int loaded = ATOMIC_NS::atomic_load(&a);
	const int old = ATOMIC_NS::atomic_exchange(&a, 3);
	*aux = loaded;
	return old * 1000 + a.load();
}

static inline long atomic_diff_bool_ops(long *aux)
{
	ATOMIC_DIFF_BOOL a(false);
	a.store(true);
	const bool loaded = a.load();
	const bool old = a.exchange(false);
	bool expected = false;
	const bool ok = a.compare_exchange_weak(expected, true);
	*aux = (loaded ? 1 : 0) * 100 + (old ? 1 : 0) * 10 + (ok ? 1 : 0);
	return a.load() ? 1 : 0;
}

static inline long atomic_diff_pointer_fetch_add_sub(long *aux)
{
	int arr[4];
	ATOMIC_DIFF_PTR p(&arr[0]);
	int *old1 = p.fetch_add(2);
	int *old2 = p.fetch_sub(1);
	*aux = ((old1 == &arr[2]) ? 1 : 0) + ((old2 == &arr[2]) ? 1 : 0) * 10;
	return (p.load() == &arr[1]) ? 1 : 0;
}

static inline long atomic_diff_pointer_incdec_compound(long *aux)
{
	int arr[8];
	ATOMIC_DIFF_PTR p(&arr[0]);
	p++;
	const int *after_post = p.load();
	++p;
	const int *after_pre = p.load();
	p += 2;
	const int *after_add = p.load();
	p -= 1;
	const int *after_sub = p.load();
	*aux = ((after_post == &arr[1]) ? 1 : 0) * 1000
	       + ((after_pre == &arr[2]) ? 1 : 0) * 100
	       + ((after_add == &arr[4]) ? 1 : 0) * 10
	       + ((after_sub == &arr[3]) ? 1 : 0);
	return (p.load() == &arr[3]) ? 1 : 0;
}

static inline long atomic_diff_pointer_cas(long *aux)
{
	int x = 1;
	int y = 2;
	ATOMIC_DIFF_PTR p(&x);
	int *expected = &x;
	const bool ok = p.compare_exchange_strong(expected, &y);
	*aux = (expected == &x) ? 1 : 0;
	return ok && (p.load() == &y) ? 1 : 0;
}

static inline long atomic_diff_flag_ops(long *aux)
{
	ATOMIC_DIFF_FLAG f;
	f.clear();
	const bool r1 = f.test_and_set();
	const bool r2 = f.test_and_set();
	f.clear();
	const bool r3 = f.test_and_set();
	f.clear();
	*aux = (r1 ? 1 : 0) * 100 + (r2 ? 1 : 0) * 10 + (r3 ? 1 : 0);
	return (r1 || !r2 || r3) ? 1 : 0;
}

static inline long atomic_diff_wide_ll_fetch_and_wrap(long *aux)
{
	const ATOMIC_DIFF_LLTYPE half = static_cast<ATOMIC_DIFF_LLTYPE>(1) << 40;
	ATOMIC_DIFF_LL a(0);
	const ATOMIC_DIFF_LLTYPE old = a.fetch_add(half);
	const ATOMIC_DIFF_LLTYPE loaded = a.load();
	const ATOMIC_DIFF_LLTYPE maxv = atomic_diff_ll_max();
	a.store(maxv);
	const ATOMIC_DIFF_LLTYPE wrapped = ++a;
	const ATOMIC_DIFF_LLTYPE minv = atomic_diff_ll_min();
	*aux = (wrapped == minv) ? 1 : 0;
	return (old == 0) && (loaded == half) ? 1 : 0;
}

static inline long atomic_diff_is_lock_free(long *aux)
{
	ATOMIC_DIFF_INT a(0);
	ATOMIC_DIFF_PTR p(0);
	const bool lf_int = a.is_lock_free();
	const bool lf_int_fn = ATOMIC_NS::atomic_is_lock_free(&a);
	const bool lf_ptr = p.is_lock_free();
	*aux = (lf_int ? 1 : 0) * 100 + (lf_int_fn ? 1 : 0) * 10 + (lf_ptr ? 1 : 0);
	return (lf_int == lf_int_fn) ? 1 : 0;
}

static inline long atomic_diff_seq_cst_single_thread_order(long *aux)
{
	/* 单线程可见性/顺序：store 后 load 必须看到；exchange 顺序断言。 */
	ATOMIC_DIFF_INT a(0);
	int trace = 0;
	a.store(1);
	trace = trace * 10 + a.load();
	a.store(2);
	trace = trace * 10 + a.load();
	const int old = a.exchange(3);
	trace = trace * 10 + old;
	trace = trace * 10 + a.load();
	*aux = trace;
	return a.load();
}

#endif /* CXX14_TESTS_ATOMIC_DIFF_CASES_HPP */
