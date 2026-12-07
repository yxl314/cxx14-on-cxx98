#ifndef _CXX14_DETAIL_ALIGNED_BUFFER_HPP
#define _CXX14_DETAIL_ALIGNED_BUFFER_HPP 1

// ===========================================================================
// cxx14/detail/platform/support/aligned_buffer.hpp —— 统一对齐存储缓冲区
//
// P21（分析 D8）：库内原有四套对齐存储实现：
//   * type_traits::aligned_storage（规范，1/2/4/8/16/32/64/128/256 对齐桶）；
//   * move/move.hpp 的 move_align8..128 + align_holder + aligned_buffer（≤128）；
//   * detail/container/hashtable_policy.hpp 的 __gnu_cxx::__aligned_buffer
//     （union 只到 long double，缺 over-aligned 标记）；
//   * detail/ext_shim.hpp 的 _Sp_aligned_buffer（marker 支持任意扩展对齐）。
// 本文件是唯一实现：底层复用规范 cxx14::aligned_storage，向上提供
// _M_addr()/_M_ptr() 访问；move 的载体、哈希节点、smart_ptr 控制块都只做
// 薄封装。
//
// 对齐能力：与规范 aligned_storage 完全一致——1/2/4/8/16/32/64/128/256
// 对齐桶内（含 over-aligned）均支持；超范围/非法对齐在实例化 ::type 时由
// aligned_storage 主模板（只声明不定义）编译期拒绝，不会静默错位。
// 存储大小/对齐 = max(sizeof(T), alignof(T))，与各旧实现逐字节一致，
// 不改变任何公开类型的布局。
// ===========================================================================

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{
namespace detail
{

// ---------------------------------------------------------------------------
// aligned_buffer<T>：大小 sizeof(T)、对齐 alignof(T) 的 POD 存储区。
//
// 用法与 GCC 的 __gnu_cxx::__aligned_buffer 一致：节点/载体只保存本缓冲区，
// 对象由上层 placement new 就地构造、显式析构（缓冲区本身不构造 T）。
// ---------------------------------------------------------------------------
template <typename _Tp>
struct aligned_buffer
{
	// 对齐桶映射交给规范 aligned_storage（1..256，over-aligned 同样命中）。
	typedef typename ::cxx14::aligned_storage<
	    sizeof(_Tp), ::cxx14::alignment_of<_Tp>::value>::type _Storage;

	_Storage _M_storage;

	void *
	_M_addr()
	{
		return static_cast<void *>(&_M_storage);
	}

	const void *
	_M_addr() const
	{
		return static_cast<const void *>(&_M_storage);
	}

	_Tp *
	_M_ptr()
	{
		return static_cast<_Tp *>(_M_addr());
	}

	const _Tp *
	_M_ptr() const
	{
		return static_cast<const _Tp *>(_M_addr());
	}
};

} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_ALIGNED_BUFFER_HPP
