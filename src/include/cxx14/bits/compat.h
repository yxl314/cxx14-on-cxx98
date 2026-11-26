#ifndef _CXX14_BITS_COMPAT_H
#define _CXX14_BITS_COMPAT_H 1

// 手写兼容层：把 libstdc++ 的内部设施与标准设施引入 cxx14 命名空间。
//
// 生成头（bits/*.h）是从 GCC 6.4 libstdc++ 逐字搬来的，代码里大量使用
// 未限定的 std 名字（move / forward / tuple / 各种 trait / __allocated_ptr
// 等）。本文件用 using 声明把它们变成 cxx14:: 的成员，从而让"只把
// namespace std 改成 cxx14"这一条变换就能编译。
//
// 注意：这里引入的是 std 的实现（编译期用随库分发的 GCC 6.4 头文件树），
// 不是本项目自己的模块。后续任务会用自研的 type_traits / move / variadic /
// atomic 模块逐步替换本文件里的条目。

#include <bits/c++config.h>
#include <type_traits>
#include <utility>
#include <tuple>
#include <functional>
#include <atomic>
#include <new>
#include <typeinfo>
#include <bits/cpp_type_traits.h>
#include <bits/functional_hash.h>
#include <bits/alloc_traits.h>
#include <bits/allocated_ptr.h>
#include <bits/hash_bytes.h>
#include <bits/move.h>
#include <ext/concurrence.h>
#include <ext/atomicity.h>
#include <ext/aligned_buffer.h>
#include <debug/assertions.h>

namespace cxx14
{

// —— 基础 ——
using std::size_t;
using std::nullptr_t;
using std::ptrdiff_t;
using std::move;
using std::forward;
using std::swap;
using std::declval;
using std::pair;
using std::tuple;
using std::get;
using std::allocator;
using std::allocator_traits;
using std::bad_alloc;
using std::nothrow;
using std::nothrow_t;
using std::addressof;
using std::reference_wrapper;
using std::binary_function;
using std::type_info;
using std::exception;

// —— 类型萃取 ——
using std::integral_constant;
using std::true_type;
using std::false_type;
using std::enable_if;
using std::conditional;
using std::is_same;
using std::is_pointer;
using std::is_reference;
using std::is_array;
using std::is_void;
using std::is_class;
using std::is_base_of;
using std::is_convertible;
using std::is_constructible;
using std::is_assignable;
using std::is_copy_constructible;
using std::is_default_constructible;
using std::is_nothrow_move_constructible;
using std::is_empty;
using std::is_function;
using std::remove_cv;
using std::remove_const;
using std::remove_volatile;
using std::remove_reference;
using std::remove_pointer;
using std::remove_extent;
using std::remove_extent_t;
using std::remove_all_extents;
using std::add_lvalue_reference;
using std::add_rvalue_reference;
using std::add_pointer;
using std::decay;
using std::common_type;
using std::aligned_storage;
using std::aligned_union;

// —— libstdc++ 内部设施 ——
using std::_Require;
using std::__and_;
using std::__or_;
using std::__not_;
using std::__hash_base;
using std::__alloc_rebind;
using std::__allocated_ptr;
using std::__addressof;
using std::_Hash_impl;

// —— 原子 ——
using std::memory_order;
using std::memory_order_relaxed;
using std::memory_order_consume;
using std::memory_order_acquire;
using std::memory_order_release;
using std::memory_order_acq_rel;
using std::memory_order_seq_cst;
using std::atomic_thread_fence;
using std::atomic_long;
using std::__atomic_base;

// __gnu_cxx 的内部设施（_Sp_locker 使用）
using __gnu_cxx::__mutex;

// hash / less 的主模板：生成头里有 cxx14::hash<shared_ptr<T>> 之类的特化，
// 且 owner_less 会用到 less。用继承方式给 cxx14 一个等价的主模板。
template <typename _Tp>
struct less : public std::less<_Tp>
{
};

template <typename _Tp>
struct hash : public std::hash<_Tp>
{
};

} // namespace cxx14

#endif // _CXX14_BITS_COMPAT_H
