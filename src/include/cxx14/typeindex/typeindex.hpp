#ifndef _CXX14_TYPEINDEX_TYPEINDEX_HPP
#define _CXX14_TYPEINDEX_TYPEINDEX_HPP 1

// ===========================================================================
// cxx14/typeindex/typeindex.hpp —— <typeindex> 的 C++98 改造版
//
// 源：GCC 6.4 libstdc++ `typeindex`（112 行，C++11 分支；C++11 以下
//     #error 屏蔽）。本库按 __cplusplus == 201402L 分支逐段拷贝：
//   - struct type_index：构造自 std::type_info、hash_code()、name()、
//     ==/!=/</<=/>/>=（除 noexcept 外结构/命名/顺序完全一致）；
//   - hash<type_index> 特化（GCC C++11 分支，DR 1182 相关类注释保留）。
//
// C++98 词汇替换：
//   - namespace std → cxx14；type_info/size_t 用宿主 C++98 标准库的
//     ::std::type_info / ::std::size_t（<typeinfo> 是 C++98 头，不重写）；
//   - noexcept 去掉；`template<typename _Tp> struct hash;` 前向声明保留，
//     并与本库 functional_hash 的主模板/特化协调（见 docs/bitset_typeindex_对齐.md）。
// ===========================================================================
#include <typeinfo>
#include <cstddef>

#include <cxx14/detail/container/functional_hash.hpp>

namespace cxx14
{

  /**
   * @brief Class type_index
   * @ingroup utilities
   *
   *  The class type_index provides a simple wrapper for type_info
   *  which can be used as an index type in associative containers
   *  (23.6) and in unordered associative containers (23.7).
   */
  struct type_index
  {
    type_index(const ::std::type_info& __rhs)
    : _M_target(&__rhs) { }

    bool
    operator==(const type_index& __rhs) const
    { return *_M_target == *__rhs._M_target; }

    bool
    operator!=(const type_index& __rhs) const
    { return *_M_target != *__rhs._M_target; }

    bool
    operator<(const type_index& __rhs) const
    { return _M_target->before(*__rhs._M_target); }

    bool
    operator<=(const type_index& __rhs) const
    { return !__rhs._M_target->before(*_M_target); }

    bool
    operator>(const type_index& __rhs) const
    { return __rhs._M_target->before(*_M_target); }

    bool
    operator>=(const type_index& __rhs) const
    { return !_M_target->before(*__rhs._M_target); }

    ::std::size_t
    hash_code() const
    {
#if __cplusplus >= 201103L
      return _M_target->hash_code();
#else
      // C++98 宿主 <typeinfo> 没有 hash_code()（C++11 新增成员）；用 name() 的
      // 字节哈希作为等价实现：同一 type_info 必得同值（type name 在进程内稳定），
      // 极端情况下不同 type 可能碰撞（std::hash::hash_code 本身也允许碰撞）。
      const char* __n = _M_target->name();
      ::std::size_t __len = 0;
      while (__n[__len] != '\0')
        ++__len;
      return detail::container::_Hash_impl::hash(__n, __len);
#endif
    }

    const char*
    name() const
    { return _M_target->name(); }

  private:
    const ::std::type_info* _M_target;
  };

  template<typename _Tp> struct hash;

  /// std::hash specialization for type_index.
  template<>
    struct hash<type_index>
    {
      typedef ::std::size_t result_type;
      typedef type_index  argument_type;

      ::std::size_t
      operator()(const type_index& __ti) const
      { return __ti.hash_code(); }
    };

} // namespace cxx14

#endif // _CXX14_TYPEINDEX_TYPEINDEX_HPP
