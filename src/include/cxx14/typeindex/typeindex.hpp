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
//     并与本库 functional_hash 的主模板/特化协调（见 docs/cxx14差分-02-STL.md）。
//
// cxx14 适配（hash_code 单一定义，BUG-TYPEINDEX-002）：
//   GCC 原文 hash_code() 在 __cplusplus >= 201103L 时委托宿主
//   std::type_info::hash_code()，否则走 name() 字节哈希；本库**统一**为
//   name() 字节哈希，使该 inline 成员在所有标准模式下只有一份定义，避免
//   C++98 TU 与 C++11+ TU 链接进同一程序时的 ODR 违规（详见函数体注释）。
// ===========================================================================
#include <typeinfo>
#include <cstddef>

#include <cxx14/container/container.hpp>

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
      // cxx14 适配：GCC 原文按 __cplusplus 分支——C++11+ 委托宿主
      // type_info::hash_code()，C++98 用 name() 字节哈希（见源 112 行文件）。
      // 本库统一使用 name() 字节哈希，原因：
      //   1) hash_code() 是类内定义的隐式 inline 成员；函数体随 __cplusplus
      //      分叉时，同一成员在 C++98 TU 与 C++11+ TU 中展开为两份不同定义，
      //      违反 ODR（[basic.def.odr]）。混合标准链接的程序（同一 ABI 下
      //      合法）中同一 type_index 会得到两个 hash 值，跨 TU 的
      //      unordered_map/unordered_set 键查找静默失败（实测 GCC/MSVC 均可
      //      复现，-O1 及以上才现形）。
      //   2) 宿主 type_info::hash_code() 是 C++11 新增成员，C++98 目标本来
      //      就不可用；统一到 name() 字节哈希后所有标准模式行为一致。
      //   3) 容器只要求“相等类型同 hash、同进程内稳定”，name() 在进程内
      //      稳定，满足要求；不同 type 的哈希碰撞本身也被 std::hash 允许。
      // 已知边界：数值与宿主 std::type_index::hash_code() 不同（数值本就不
      // 跨实现承诺；差分测试只比较不变量，不比较具体数值）。
      const char* __n = _M_target->name();
      ::std::size_t __len = 0;
      while (__n[__len] != '\0')
        ++__len;
      return ::cxx14::container::_Hash_impl::hash(__n, __len);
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
