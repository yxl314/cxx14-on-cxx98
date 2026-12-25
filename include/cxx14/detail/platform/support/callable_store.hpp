#ifndef CXX14_DETAIL_CALLABLE_STORE_HPP
#define CXX14_DETAIL_CALLABLE_STORE_HPP 1

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

namespace cxx14
{

template <typename _Tp>
class reference_wrapper;

namespace detail
{

template <typename _Tp>
struct __decay_arg
{
  typedef typename decay<_Tp>::type type;
};

template <typename _Tp>
struct __decay_arg<tag<_Tp> >
{
  typedef _Tp type;
};

namespace callable
{

template <typename _Tp>
struct _Unwrap_arg
{
  static _Tp &
  _M_get (_Tp &__t)
  {
    return __t;
  }
};

template <typename _Tp>
struct _Unwrap_arg<reference_wrapper<_Tp> >
{
  static _Tp &
  _M_get (reference_wrapper<_Tp> &__t)
  {
    return __t.get ();
  }
};

template <typename _Tp>
struct _Bind_stored
{
  typedef typename decay<_Tp>::type type;
};

template <typename _Tp>
struct _Bind_store
{
  typedef typename decay<const _Tp &>::type type;
  typedef const _Tp &param;

  static type
  _M_make (const _Tp &__t)
  {
    return type (__t);
  }
};

template <typename _Tp>
struct _Bind_store<_Tp &>
{
  typedef reference_wrapper<_Tp> type;
  typedef _Tp &param;

  static type
  _M_make (_Tp &__t)
  {
    return type (__t);
  }
};

template <typename _Tp, bool = ::cxx14::move_detail::has_tag_ctor<_Tp>::value>
struct _Bind_tag_init
{
  static const tag<_Tp> &
  _M_get (const tag<_Tp> &__t)
  {
    return __t;
  }
};

template <typename _Tp>
struct _Bind_tag_init<_Tp, false>
{
  static const _Tp &
  _M_get (const tag<_Tp> &__t)
  {
    return __t.get ();
  }
};

template <typename _Tp>
struct _Bind_store<tag<_Tp> >
{
  typedef _Tp type;
  typedef const tag<_Tp> &param;

  static type
  _M_make (const tag<_Tp> &__t)
  {
    return type (_Bind_tag_init<_Tp>::_M_get (__t));
  }
};

template <typename _Tp>
struct _Bind_store<rvalue<_Tp> >
{
  typedef _Tp type;
  typedef const rvalue<_Tp> &param;

  static type
  _M_make (const rvalue<_Tp> &__t)
  {
    return type (_Bind_tag_init<_Tp>::_M_get (static_cast<const tag<_Tp> &> (__t)));
  }
};

}
}
}

#endif
