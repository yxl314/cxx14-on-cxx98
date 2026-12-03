#ifndef _CXX14_CONTAINER_ADDRESSOF_HPP
#define _CXX14_CONTAINER_ADDRESSOF_HPP 1

// ===========================================================================
// cxx14/detail/container/addressof.hpp —— addressof 唯一实现（P22 / D3）
//
// 库内原有五份「绕过用户重载 operator& 取真实地址」实现：
//   * detail/ext_shim.hpp 的 std::__addressof（P18 已删除，业务改薄转发）；
//   * detail/container/memory.hpp 的 cxx14::addressof；
//   * detail/container/allocator.hpp 的 detail::container::__addressof；
//   * iterator/iterator.hpp 的 iterator_detail::__addressof；
//   * functional/reference_wrapper.hpp 的 _Refwrap_addressof（三种偏特化）。
// P22 起本头是唯一实现：公开实体仍是 cxx14::addressof（由 memory.hpp
// include 本头后对使用者可见），其余名字都是薄转发：
//   * detail::container::__addressof  -> cxx14::addressof
//   * iterator_detail::__addressof    -> cxx14::addressof
//   * _Refwrap_addressof<false,false> -> cxx14::addressof（另两档保留
//     const 对象/函数类型的语义差异，见 reference_wrapper.hpp）。
//
// 本头是叶子头（不 include 任何库头/系统头），供最底层 allocator/iterator
// 薄转发时零依赖引入，避免层叠反向依赖。
// ===========================================================================

namespace cxx14
{

// GCC: bits/move.h 的 std::addressof（C++11 起 std::addressof）。
template <typename _Tp>
inline _Tp *
addressof(_Tp &__r) throw()
{
	return reinterpret_cast<_Tp *>(
		&const_cast<char &>(reinterpret_cast<const volatile char &>(__r)));
}

} // namespace cxx14

#endif // _CXX14_CONTAINER_ADDRESSOF_HPP
