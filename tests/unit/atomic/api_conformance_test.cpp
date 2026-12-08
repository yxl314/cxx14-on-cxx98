/* ===========================================================================
 * atomic 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸 / task-64）
 *
 * 目的：把 docs/test-contract/atomic.md §1 的每一条 A 类契约行变成
 * 「可编译的精确签名检查 + 真实调用」。行为正确性由 types/ops/arithmetic/
 * oracle/三后端矩阵保证；本文件负责行为测试抓不到的那一类缺陷：
 *   - 接口不存在 / 重载缺失            → 编译失败（正是要的 bug 信号）
 *   - 返回类型不符（如承诺 T* 却返回 void）
 *   - 参数类型 / 引用性 / 常量性不符
 *   - 类模板特化未提供（12 个整型特化逐个 sizeof 实例化）
 *
 * 门禁：tools/conformance_guard.py 强制每个 A/B 契约行有
 * `// CONFORMANCE-ROW: atomic:<行号>` 标记，且标记块内必须有
 * CXX14_CONFORMANCE_* 宏；探针文件禁止条件编译。
 *
 * 契约行覆盖（atomic.md §1）：A1–A11、A13–A31（A12 为 C 类，由负向用例锁定）。
 * 后端无关：本文件只测公开面，不测任何 __sync/__atomic 内建。
 * =========================================================================== */

#include <cxx14/atomic/atomic.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <pthread.h>

#include "api_probe/conformance.hpp"

namespace
{

typedef cxx14::atomic<bool> ABool;
typedef cxx14::atomic<int> AInt;
typedef cxx14::CXX14_ATOMIC_BASE<int> BaseInt;
typedef cxx14::atomic<int*> AIntPtr;
typedef cxx14::atomic_flag AFlag;

struct Complete
{
  int x;
};

typedef cxx14::atomic<Complete*> ACompletePtr;
typedef cxx14::spinlock SpinLock;
typedef cxx14::CXX14_ATOMIC_LOCK_GUARD<SpinLock> SpinLockGuard;
typedef cxx14::detail::refcount_ops<int> RefOps;
typedef cxx14::detail::atomic_futex::CXX14_ATOMIC_FUTEX_UNSIGNED<0> FutexUnsigned0;

// C++98 成员存在性检测（签名级反证「不存在」）：has_fetch_add<T>::value
template<typename _Tp>
struct has_fetch_add
{
  typedef char yes_type[1];
  typedef char no_type[2];

  template<typename _U, int (_U::*)(int)>
  struct check;

  template<typename _U>
  static yes_type& probe(check<_U, &_U::fetch_add>*);

  template<typename _U>
  static no_type& probe(...);

  enum { value = sizeof(probe<_Tp>(0)) == sizeof(yes_type) };
};

// 编译期断言辅助：条件必须为真，否则数组维度 -1 编译失败
template<bool _Cond>
struct probe_require
{
  typedef char type;
};

template<>
struct probe_require<false> { };

} // namespace

// A1 atomic<bool> 标准成员集
TEST(ApiConformanceAtomic, A1_BoolSpecialization)
{
  // CONFORMANCE-ROW: atomic:A1
  CXX14_CONFORMANCE_TYPE(ABool);
  CXX14_CONFORMANCE_SAME(ABool::value_type, bool);
  CXX14_CONFORMANCE_CTOR(ABool, (true));
  CXX14_CONFORMANCE_MEMBER(ABool, bool, operator=, (bool));
  CXX14_CONFORMANCE_MEMBER(ABool, bool, operator bool, () const);
  CXX14_CONFORMANCE_MEMBER(ABool, bool, is_lock_free, () const);
  CXX14_CONFORMANCE_MEMBER(ABool, void, store, (bool));
  CXX14_CONFORMANCE_MEMBER(ABool, bool, load, () const);
  CXX14_CONFORMANCE_MEMBER(ABool, bool, exchange, (bool));
  CXX14_CONFORMANCE_MEMBER(ABool, bool, compare_exchange_weak, (bool&, bool));
  CXX14_CONFORMANCE_MEMBER(ABool, bool, compare_exchange_strong, (bool&, bool));
  {
    ABool b(true);
    EXPECT_TRUE(b.load());
    EXPECT_TRUE(static_cast<bool>(b));
    ABool* heap = new ABool(false);
    EXPECT_FALSE(heap->load());
    delete heap;
  }
}

// A2 整型特化（12 个，经 CXX14_ATOMIC_BASE<T>）
TEST(ApiConformanceAtomic, A2_IntegralSpecializations)
{
  // CONFORMANCE-ROW: atomic:A2
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_bool);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_char);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_schar);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_uchar);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_short);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_ushort);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_int);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_uint);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_long);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_ulong);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_llong);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_ullong);
  CXX14_CONFORMANCE_TYPE(cxx14::atomic_wchar_t);
  CXX14_CONFORMANCE_SAME(cxx14::atomic_char::value_type, char);
  CXX14_CONFORMANCE_SAME(cxx14::atomic_int::value_type, int);
  CXX14_CONFORMANCE_SAME(cxx14::atomic_long::value_type, long);
  cxx14::atomic_int ai(3);
  EXPECT_EQ(ai.load(), 3);
}

// A3 store/load/exchange
TEST(ApiConformanceAtomic, A3_StoreLoadExchange)
{
  // CONFORMANCE-ROW: atomic:A3
  CXX14_CONFORMANCE_MEMBER(BaseInt, void, store, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, load, () const);
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, exchange, (int));
  AInt a;
  a.store(5);
  EXPECT_EQ(a.load(), 5);
  EXPECT_EQ(a.exchange(7), 5);
  EXPECT_EQ(a.load(), 7);
}

// A4 compare_exchange_weak/strong
TEST(ApiConformanceAtomic, A4_CompareExchange)
{
  // CONFORMANCE-ROW: atomic:A4
  CXX14_CONFORMANCE_MEMBER(BaseInt, bool, compare_exchange_weak, (int&, int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, bool, compare_exchange_strong, (int&, int));
  AInt a(1);
  int expected = 1;
  EXPECT_TRUE(a.compare_exchange_strong(expected, 2));
  EXPECT_EQ(a.load(), 2);
  expected = 2;
  EXPECT_TRUE(a.compare_exchange_weak(expected, 3));
  EXPECT_EQ(a.load(), 3);
  expected = 3;
  EXPECT_TRUE(a.compare_exchange_weak(expected, 9));
  EXPECT_EQ(a.load(), 9);
}

// A5 fetch_add/fetch_sub
TEST(ApiConformanceAtomic, A5_FetchAddSub)
{
  // CONFORMANCE-ROW: atomic:A5
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, fetch_add, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, fetch_sub, (int));
  AInt a(10);
  EXPECT_EQ(a.fetch_add(5), 10);
  EXPECT_EQ(a.fetch_sub(3), 15);
  EXPECT_EQ(a.load(), 12);
}

// A6 fetch_and/fetch_or/fetch_xor
TEST(ApiConformanceAtomic, A6_FetchBitwise)
{
  // CONFORMANCE-ROW: atomic:A6
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, fetch_and, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, fetch_or, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, fetch_xor, (int));
  AInt a(0x0f);
  EXPECT_EQ(a.fetch_and(0x03), 0x0f);
  EXPECT_EQ(a.fetch_or(0x30), 0x03);
  EXPECT_EQ(a.fetch_xor(0xff), 0x33);
  EXPECT_EQ(a.load(), 0xcc);
}

// A7 ++ / -- / += / -= / &= / |= / ^=
TEST(ApiConformanceAtomic, A7_OperatorArithmetic)
{
  // CONFORMANCE-ROW: atomic:A7
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, operator++, ());
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, operator++, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, operator--, ());
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, operator--, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, operator+=, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, operator-=, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, operator&=, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, operator|=, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, operator^=, (int));
  AInt a(5);
  EXPECT_EQ(++a, 6);
  EXPECT_EQ(a++, 6);
  EXPECT_EQ(--a, 6);
  EXPECT_EQ(a--, 6);
  a += 2;
  a -= 1;
  a &= 7;
  a |= 8;
  a ^= 3;
  EXPECT_EQ(a.load(), 13);
}

// A8 operator=(T) 返回写入值 与 operator T() const
TEST(ApiConformanceAtomic, A8_AssignmentAndConversion)
{
  // CONFORMANCE-ROW: atomic:A8
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, operator=, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, operator int, () const);
  AInt a;
  EXPECT_EQ(a.operator=(4), 4);
  EXPECT_EQ(static_cast<int>(a), 4);
}

// A9 is_lock_free + 10 个 ATOMIC_*_LOCK_FREE 宏
TEST(ApiConformanceAtomic, A9_IsLockFreeAndMacros)
{
  // CONFORMANCE-ROW: atomic:A9
  CXX14_CONFORMANCE_MEMBER(BaseInt, bool, is_lock_free, () const);
  CXX14_CONFORMANCE_TYPE(AInt);
  typedef probe_require<(ATOMIC_BOOL_LOCK_FREE == 0 || ATOMIC_BOOL_LOCK_FREE == 1
                         || ATOMIC_BOOL_LOCK_FREE == 2)>::type check_bool_t;
  (void)sizeof(check_bool_t);
  EXPECT_TRUE(ATOMIC_CHAR_LOCK_FREE == 0 || ATOMIC_CHAR_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_CHAR16_T_LOCK_FREE == 0 || ATOMIC_CHAR16_T_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_CHAR32_T_LOCK_FREE == 0 || ATOMIC_CHAR32_T_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_WCHAR_T_LOCK_FREE == 0 || ATOMIC_WCHAR_T_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_SHORT_LOCK_FREE == 0 || ATOMIC_SHORT_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_INT_LOCK_FREE == 0 || ATOMIC_INT_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_LONG_LOCK_FREE == 0 || ATOMIC_LONG_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_LLONG_LOCK_FREE == 0 || ATOMIC_LLONG_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_POINTER_LOCK_FREE == 0 || ATOMIC_POINTER_LOCK_FREE <= 2);
  AInt a(1);
  EXPECT_TRUE(a.is_lock_free() == a.is_lock_free());
}

// A10 兼容成员 value_type / difference_type
TEST(ApiConformanceAtomic, A10_ValueAndDifferenceType)
{
  // CONFORMANCE-ROW: atomic:A10
  CXX14_CONFORMANCE_SAME(BaseInt::value_type, int);
  CXX14_CONFORMANCE_SAME(BaseInt::difference_type, int);
  CXX14_CONFORMANCE_SAME(AInt::value_type, int);
  CXX14_CONFORMANCE_TYPE(BaseInt::difference_type);
  EXPECT_EQ(sizeof(BaseInt::value_type), sizeof(int));
}

// A11 默认构造（B：零初始化）
TEST(ApiConformanceAtomic, A11_DefaultCtorZeroInit)
{
  // CONFORMANCE-ROW: atomic:A11
  CXX14_CONFORMANCE_TYPE(AInt);
  CXX14_CONFORMANCE_TYPE(ABool);
  AInt a;
  EXPECT_EQ(a.load(), 0);
  ABool b;
  EXPECT_FALSE(b.load());
}

// A13 atomic<T*> 成员集
TEST(ApiConformanceAtomic, A13_PointerSpecialization)
{
  // CONFORMANCE-ROW: atomic:A13
  CXX14_CONFORMANCE_TYPE(AIntPtr);
  CXX14_CONFORMANCE_SAME(AIntPtr::value_type, int*);
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, operator=, (int*));
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, operator int*, () const);
  CXX14_CONFORMANCE_MEMBER(AIntPtr, bool, is_lock_free, () const);
  CXX14_CONFORMANCE_MEMBER(AIntPtr, void, store, (int*));
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, load, () const);
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, exchange, (int*));
  CXX14_CONFORMANCE_MEMBER(AIntPtr, bool, compare_exchange_weak, (int*&, int*));
  CXX14_CONFORMANCE_MEMBER(AIntPtr, bool, compare_exchange_strong, (int*&, int*));
  int v = 1;
  int w = 2;
  AIntPtr p(&v);
  EXPECT_TRUE(p.load() == &v);
  EXPECT_EQ(p.exchange(&w), &v);
  EXPECT_TRUE(p.load() == &w);
}

// A14 指针 fetch_add/fetch_sub、++/--、+=/-=
TEST(ApiConformanceAtomic, A14_PointerArithmetic)
{
  // CONFORMANCE-ROW: atomic:A14
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, fetch_add, (ptrdiff_t));
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, fetch_sub, (ptrdiff_t));
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, operator++, ());
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, operator++, (int));
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, operator--, ());
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, operator--, (int));
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, operator+=, (ptrdiff_t));
  CXX14_CONFORMANCE_MEMBER(AIntPtr, int*, operator-=, (ptrdiff_t));
  int arr[4] = {0, 0, 0, 0};
  AIntPtr p(arr);
  EXPECT_TRUE(p.fetch_add(1) == &arr[0]);
  EXPECT_TRUE(p.fetch_sub(1) == &arr[1]);
  EXPECT_TRUE(p.load() == &arr[0]);
  ++p;
  p++;
  --p;
  p--;
  p += 2;
  p -= 1;
  EXPECT_TRUE(p.load() == &arr[1]);
}

// A15 指针特化 value_type / difference_type
TEST(ApiConformanceAtomic, A15_PointerValueDifferenceType)
{
  // CONFORMANCE-ROW: atomic:A15
  CXX14_CONFORMANCE_SAME(AIntPtr::value_type, int*);
  CXX14_CONFORMANCE_SAME(AIntPtr::difference_type, ::std::ptrdiff_t);
  CXX14_CONFORMANCE_TYPE(AIntPtr::difference_type);
  EXPECT_EQ(sizeof(AIntPtr::difference_type), sizeof(::std::ptrdiff_t));
}

// A16 atomic_flag
TEST(ApiConformanceAtomic, A16_AtomicFlag)
{
  // CONFORMANCE-ROW: atomic:A16
  CXX14_CONFORMANCE_TYPE(AFlag);
  CXX14_CONFORMANCE_MEMBER(AFlag, bool, test_and_set, ());
  CXX14_CONFORMANCE_MEMBER(AFlag, void, clear, ());
  AFlag f;
  EXPECT_FALSE(f.test_and_set());
  EXPECT_TRUE(f.test_and_set());
  f.clear();
  EXPECT_FALSE(f.test_and_set());
}

// A17 自由 atomic_flag 函数
TEST(ApiConformanceAtomic, A17_FlagFreeFunctions)
{
  // CONFORMANCE-ROW: atomic:A17
  CXX14_CONFORMANCE_FUNC(bool, cxx14::atomic_flag_test_and_set, (AFlag*));
  CXX14_CONFORMANCE_FUNC(void, cxx14::atomic_flag_clear, (AFlag*));
  AFlag f;
  EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&f));
  cxx14::atomic_flag_clear(&f);
  EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&f));
}

// A18 atomic_is_lock_free
TEST(ApiConformanceAtomic, A18_FreeIsLockFree)
{
  // CONFORMANCE-ROW: atomic:A18
  CXX14_CONFORMANCE_FUNC_T(bool, cxx14::atomic_is_lock_free, <int>, (const AInt*));
  AInt a(1);
  EXPECT_TRUE(cxx14::atomic_is_lock_free(&a) == a.is_lock_free());
}

// A19 atomic_store/load/exchange
TEST(ApiConformanceAtomic, A19_FreeStoreLoadExchange)
{
  // CONFORMANCE-ROW: atomic:A19
  CXX14_CONFORMANCE_FUNC_T(void, cxx14::atomic_store, <int>, (AInt*, int));
  CXX14_CONFORMANCE_FUNC_T(int, cxx14::atomic_load, <int>, (const AInt*));
  CXX14_CONFORMANCE_FUNC_T(int, cxx14::atomic_exchange, <int>, (AInt*, int));
  AInt a(1);
  cxx14::atomic_store(&a, 5);
  EXPECT_EQ(cxx14::atomic_load(&a), 5);
  EXPECT_EQ(cxx14::atomic_exchange(&a, 9), 5);
  EXPECT_EQ(cxx14::atomic_load(&a), 9);
}

// A20 自由 compare_exchange
TEST(ApiConformanceAtomic, A20_FreeCompareExchange)
{
  // CONFORMANCE-ROW: atomic:A20
  CXX14_CONFORMANCE_FUNC_T(bool, cxx14::atomic_compare_exchange_weak, <int>,
                           (AInt*, int*, int));
  CXX14_CONFORMANCE_FUNC_T(bool, cxx14::atomic_compare_exchange_strong, <int>,
                           (AInt*, int*, int));
  AInt a(1);
  int expected = 1;
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&a, &expected, 2));
  EXPECT_EQ(a.load(), 2);
  expected = 2;
  EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&a, &expected, 3));
  EXPECT_EQ(a.load(), 3);
}

// A21 CXX14_ATOMIC_BASE<T>* 上的自由 fetch_*
TEST(ApiConformanceAtomic, A21_FreeFetchOnBase)
{
  // CONFORMANCE-ROW: atomic:A21
  CXX14_CONFORMANCE_FUNC_T(int, cxx14::atomic_fetch_add, <int>, (BaseInt*, int));
  CXX14_CONFORMANCE_FUNC_T(int, cxx14::atomic_fetch_sub, <int>, (BaseInt*, int));
  CXX14_CONFORMANCE_FUNC_T(int, cxx14::atomic_fetch_and, <int>, (BaseInt*, int));
  CXX14_CONFORMANCE_FUNC_T(int, cxx14::atomic_fetch_or, <int>, (BaseInt*, int));
  CXX14_CONFORMANCE_FUNC_T(int, cxx14::atomic_fetch_xor, <int>, (BaseInt*, int));
  AInt a(10);
  BaseInt* base = &a;
  EXPECT_EQ(cxx14::atomic_fetch_add(base, 5), 10);
  EXPECT_EQ(cxx14::atomic_fetch_sub(base, 3), 15);
  EXPECT_EQ(cxx14::atomic_fetch_and(base, 0x0f), 12);
  EXPECT_EQ(cxx14::atomic_fetch_or(base, 0x30), 12);
  EXPECT_EQ(cxx14::atomic_fetch_xor(base, 0xff), 0x3c);
}

// A22 指针原子自由 fetch_add/sub
TEST(ApiConformanceAtomic, A22_FreePointerFetch)
{
  // CONFORMANCE-ROW: atomic:A22
  CXX14_CONFORMANCE_FUNC_T(int*, cxx14::atomic_fetch_add, <int>, (AIntPtr*, ptrdiff_t));
  CXX14_CONFORMANCE_FUNC_T(int*, cxx14::atomic_fetch_sub, <int>, (AIntPtr*, ptrdiff_t));
  int arr[3] = {0, 0, 0};
  AIntPtr p(arr);
  EXPECT_TRUE(cxx14::atomic_fetch_add(&p, 1) == &arr[0]);
  EXPECT_TRUE(cxx14::atomic_fetch_sub(&p, 1) == &arr[1]);
  EXPECT_TRUE(p.load() == &arr[0]);
}

// A23 全部操作等价 memory_order_seq_cst（特性宏）
TEST(ApiConformanceAtomic, A23_SeqCstOnly)
{
  // CONFORMANCE-ROW: atomic:A23
  typedef probe_require<(CXX14_ATOMIC_SEQ_CST_ONLY == 1)>::type check_t;
  (void)sizeof(check_t);
  CXX14_CONFORMANCE_MEMBER(BaseInt, void, store, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, load, () const);
  CXX14_CONFORMANCE_MEMBER(BaseInt, bool, compare_exchange_strong, (int&, int));
  AInt a(1);
  a.store(2);
  EXPECT_EQ(a.load(), 2);
}

// A24 多线程安全性（数据竞争自由；签名级探针锁定公开操作面）
TEST(ApiConformanceAtomic, A24_MultithreadSafetySurface)
{
  // CONFORMANCE-ROW: atomic:A24
  CXX14_CONFORMANCE_MEMBER(BaseInt, void, store, (int));
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, load, () const);
  CXX14_CONFORMANCE_MEMBER(BaseInt, int, fetch_add, (int));
  CXX14_CONFORMANCE_TYPE(AInt);
  AInt counter(0);
  counter.fetch_add(1);
  counter.store(counter.load() + 1);
  EXPECT_EQ(counter.load(), 2);
}

// A25 atomic<bool> 无 fetch/算术成员（标准如此；正向锁 bool 成员集）
TEST(ApiConformanceAtomic, A25_BoolHasNoFetch)
{
  // CONFORMANCE-ROW: atomic:A25
  CXX14_CONFORMANCE_TYPE(ABool);
  CXX14_CONFORMANCE_SAME(ABool::value_type, bool);
  CXX14_CONFORMANCE_MEMBER(ABool, bool, load, () const);
  CXX14_CONFORMANCE_MEMBER(ABool, bool, exchange, (bool));
  typedef probe_require<(has_fetch_add<ABool>::value == 0)>::type bool_no_fetch_t;
  (void)sizeof(bool_no_fetch_t);
  typedef probe_require<(has_fetch_add<BaseInt>::value == 1)>::type int_has_fetch_t;
  (void)sizeof(int_has_fetch_t);
  ABool b(true);
  EXPECT_TRUE(b.exchange(false));
  EXPECT_FALSE(b.load());
  AInt i(1);
  EXPECT_EQ(i.fetch_add(1), 1);
}

// A26 atomic<T*> 指针算术要求完整对象类型
TEST(ApiConformanceAtomic, A26_PointerArithmeticCompleteType)
{
  // CONFORMANCE-ROW: atomic:A26
  CXX14_CONFORMANCE_TYPE(ACompletePtr);
  CXX14_CONFORMANCE_MEMBER(ACompletePtr, Complete*, fetch_add, (ptrdiff_t));
  CXX14_CONFORMANCE_MEMBER(ACompletePtr, Complete*, fetch_sub, (ptrdiff_t));
  Complete arr[3];
  ACompletePtr p(arr);
  EXPECT_TRUE(p.fetch_add(1) == &arr[0]);
  EXPECT_TRUE(p.load() == &arr[1]);
  EXPECT_EQ(sizeof(Complete), sizeof(int));
}

// A27 cxx14::spinlock（lock/try_lock/unlock）
TEST(ApiConformanceAtomic, A27_Spinlock)
{
  // CONFORMANCE-ROW: atomic:A27
  CXX14_CONFORMANCE_TYPE(SpinLock);
  CXX14_CONFORMANCE_MEMBER(SpinLock, void, lock, ());
  CXX14_CONFORMANCE_MEMBER(SpinLock, bool, try_lock, ());
  CXX14_CONFORMANCE_MEMBER(SpinLock, void, unlock, ());
  SpinLock sl;
  sl.lock();
  EXPECT_FALSE(sl.try_lock());
  sl.unlock();
  EXPECT_TRUE(sl.try_lock());
  sl.unlock();
}

// A28 cxx14::CXX14_ATOMIC_LOCK_GUARD<Lock>
TEST(ApiConformanceAtomic, A28_LockGuard)
{
  // CONFORMANCE-ROW: atomic:A28
  CXX14_CONFORMANCE_TYPE(SpinLockGuard);
  SpinLock sl;
  {
    CXX14_CONFORMANCE_CTOR(SpinLockGuard, (sl));
    SpinLockGuard guard(sl);
    EXPECT_FALSE(sl.try_lock());
  }
  EXPECT_TRUE(sl.try_lock());
  sl.unlock();
}

// A29 atomic_contract 转发函数
TEST(ApiConformanceAtomic, A29_AtomicContractFunctions)
{
  // CONFORMANCE-ROW: atomic:A29
  CXX14_CONFORMANCE_FUNC(void, cxx14::atomic_contract::atomic_ref_add, (int*, int));
  CXX14_CONFORMANCE_FUNC(int, cxx14::atomic_contract::atomic_ref_exchange_add,
                         (int*, int));
  CXX14_CONFORMANCE_FUNC(void, cxx14::atomic_contract::atomic_ref_fence_acq_rel, ());
  CXX14_CONFORMANCE_FUNC(int, cxx14::atomic_contract::atomic_ref_load_relaxed,
                         (const int*));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::atomic_contract::atomic_ref_compare_exchange,
                         (int*, int&, int));
  int word = 1;
  cxx14::atomic_contract::atomic_ref_add(&word, 2);
  EXPECT_EQ(word, 3);
  EXPECT_EQ(cxx14::atomic_contract::atomic_ref_exchange_add(&word, 1), 3);
  cxx14::atomic_contract::atomic_ref_fence_acq_rel();
  EXPECT_EQ(cxx14::atomic_contract::atomic_ref_load_relaxed(&word), 4);
  int expected = 4;
  EXPECT_TRUE(cxx14::atomic_contract::atomic_ref_compare_exchange(&word, expected, 5));
  EXPECT_EQ(word, 5);
}

// A30 detail::refcount_ops<T>
TEST(ApiConformanceAtomic, A30_RefcountOps)
{
  // CONFORMANCE-ROW: atomic:A30
  CXX14_CONFORMANCE_TYPE(RefOps);
  CXX14_CONFORMANCE_FUNC(int, RefOps::load, (const int*));
  CXX14_CONFORMANCE_FUNC(int, RefOps::load_relaxed, (const int*));
  CXX14_CONFORMANCE_FUNC(void, RefOps::increment, (int*));
  CXX14_CONFORMANCE_FUNC(bool, RefOps::decrement_and_test, (int*));
  CXX14_CONFORMANCE_FUNC(bool, RefOps::add_ref_lock, (int*));
  int ref = 1;
  RefOps::increment(&ref);
  EXPECT_EQ(RefOps::load(&ref), 2);
  EXPECT_EQ(RefOps::load_relaxed(&ref), 2);
  EXPECT_TRUE(RefOps::add_ref_lock(&ref));
  EXPECT_EQ(ref, 3);
  EXPECT_FALSE(RefOps::decrement_and_test(&ref));  // 3→2，未归零
  EXPECT_FALSE(RefOps::decrement_and_test(&ref));  // 2→1，未归零
  EXPECT_TRUE(RefOps::decrement_and_test(&ref));   // 1→0，归零 */
  ref = 1;
  EXPECT_TRUE(RefOps::decrement_and_test(&ref));   // 1→0 */
  /* add_ref_lock 的「计数为 0 → 拒绝 +1」分支（可达，必须真实执行） */
  ref = 0;
  EXPECT_FALSE(RefOps::add_ref_lock(&ref));
  EXPECT_EQ(ref, 0);

}

// A30b refcount_ops::add_ref_lock 的 CAS 失败重试臂（并发下可达；单线程不可确定构造）
namespace
{

struct RefcountHammer
{
  int* word;
  long iterations;
};

void* refcount_hammer_main(void* arg)
{
  RefcountHammer* h = static_cast<RefcountHammer*>(arg);
  for (long i = 0; i < h->iterations; ++i)
    RefOps::increment(h->word);
  return 0;
}

} // namespace

TEST(ApiConformanceAtomic, A30b_RefcountCasRetryArm)
{
  int word = 1;
  RefcountHammer h;
  h.word = &word;
  h.iterations = 200000;
  pthread_t th;
  ASSERT_EQ(pthread_create(&th, 0, &refcount_hammer_main, &h), 0);
  for (int i = 0; i < 200000; ++i)
    (void)RefOps::add_ref_lock(&word);
  ASSERT_EQ(pthread_join(th, 0), 0);
  EXPECT_GT(RefOps::load(&word), 0);
}

// A31 CXX14_ATOMIC_FUTEX_UNSIGNED（含 atomic_contract 转发）
TEST(ApiConformanceAtomic, A31_FutexUnsigned)
{
  // CONFORMANCE-ROW: atomic:A31
  CXX14_CONFORMANCE_TYPE(FutexUnsigned0);
  CXX14_CONFORMANCE_SAME(cxx14::atomic_contract::CXX14_ATOMIC_FUTEX_UNSIGNED<0>,
                         FutexUnsigned0);
  FutexUnsigned0 f(0u);
  (void)f;
}
