#ifndef CXX14_DETAIL_PLATFORM_SUPPORT_ADDRESSOF_HPP
#define CXX14_DETAIL_PLATFORM_SUPPORT_ADDRESSOF_HPP 1

// ===========================================================================
// cxx14/detail/platform/support/addressof.hpp —— addressof 唯一实现
//
// 库内原有五份「绕过用户重载 operator& 取真实地址」实现：
//   * detail/ext_shim.hpp 的 std::__addressof（P18 已删除，业务改薄转发）；
//   * detail/container/memory.hpp 的 cxx14::addressof；
//   * detail/container/allocator.hpp 的 detail::container::__addressof；
//   * iterator/iterator.hpp 的 iterator_detail::__addressof；
//   * functional/reference_wrapper.hpp 的 _Refwrap_addressof（三种偏特化）。
//
// P22 起本头是唯一实现：公开实体是 cxx14::addressof，其余名字都是薄转发：
//   * detail::container::__addressof  -> cxx14::addressof
//   * iterator_detail::__addressof    -> cxx14::addressof
//   * _Refwrap_addressof<false,false> -> cxx14::addressof（另两档保留
//     const 对象/函数类型的语义差异，见 reference_wrapper.hpp）。
//
// v8.1（T5 门禁收口）：本头由 `detail/iterator/addressof.hpp` 迁入平台层
// support/（owner = platform）。原因：addressof 被 move/iterator/memory/
// container/smart_ptr/functional/error 等**多个模块**共享，属于「无单模块
// owner 的基础设施」，落在任一模块 detail 都会迫使别的模块公共头跨模块
// include（module_guard cross_module_detail）。support/ 是平台层统一收口的
// 共享设施层（与 traits_minimal / callable_store / tuple 同层），由各模块
// 私有 detail 适配层（如 move/detail/addressof_include.hpp）或既有转发头
// 引入；旧的 `detail/iterator/addressof.hpp` 保留为兼容转发入口。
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

#endif // CXX14_DETAIL_PLATFORM_SUPPORT_ADDRESSOF_HPP
