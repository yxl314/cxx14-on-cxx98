#ifndef CXX14_TYPEINDEX_TYPEINDEX_HPP
#define CXX14_TYPEINDEX_TYPEINDEX_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <typeinfo>
#include <cstddef>

#include <cxx14/container/container.hpp>

namespace cxx14
{

  struct type_index
  {
    type_index(const ::std::type_info& __rhs) CXX14_DETAIL_NOEXCEPT
    : _M_target(&__rhs) { }

    bool
    operator==(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return *_M_target == *__rhs._M_target; }

    bool
    operator!=(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return *_M_target != *__rhs._M_target; }

    bool
    operator<(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return _M_target->before(*__rhs._M_target); }

    bool
    operator<=(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return !__rhs._M_target->before(*_M_target); }

    bool
    operator>(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return __rhs._M_target->before(*_M_target); }

    bool
    operator>=(const type_index& __rhs) const CXX14_DETAIL_NOEXCEPT
    { return !_M_target->before(*__rhs._M_target); }

    ::std::size_t
    hash_code() const CXX14_DETAIL_NOEXCEPT
    {
      const char* __n = _M_target->name();
      ::std::size_t __len = 0;
      while (__n[__len] != '\0')
        ++__len;
      return ::cxx14::container::_Hash_impl::hash(__n, __len);
    }

    const char*
    name() const CXX14_DETAIL_NOEXCEPT
    { return _M_target->name(); }

  private:
    const ::std::type_info* _M_target;
  };

  template<typename _Tp> struct hash;

  template<>
    struct hash<type_index>
    {
      typedef ::std::size_t result_type;
      typedef type_index  argument_type;

      ::std::size_t
      operator()(const type_index& __ti) const CXX14_DETAIL_NOEXCEPT
      { return __ti.hash_code(); }
    };

}

#endif
