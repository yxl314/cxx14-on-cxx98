#ifndef CXX14_FUNCTIONAL_RESULT_OF_HPP
#define CXX14_FUNCTIONAL_RESULT_OF_HPP 1

#include <cstddef>
#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{

template <typename _Tp>
class reference_wrapper;

namespace detail
{
namespace functional
{

template <typename _Tp>
class _Has_result_type_helper
{
  template <typename _Up>
  struct _Wrap_type
  {
  };

  template <typename _Up>
  static char
  __test(_Wrap_type<typename _Up::result_type> *);

  template <typename _Up>
  static char (&__test(...))[2];

public:
  static const bool value = sizeof(__test<_Tp>(0)) == sizeof(char);
};

template <typename _Tp>
struct _Has_result_type
    : public integral_constant<bool,
                               _Has_result_type_helper<
                                   typename remove_cv<_Tp>::type>::value>
{
};

template <bool _Has, typename _Functor>
struct _Maybe_get_result_type
{
};

template <typename _Functor>
struct _Maybe_get_result_type<true, _Functor>
{
  typedef typename _Functor::result_type result_type;
};

template <typename _Functor>
struct _Weak_result_type_impl
    : public _Maybe_get_result_type<_Has_result_type<_Functor>::value, _Functor>
{
};

template <typename _Res>
struct _Weak_result_type_impl<_Res()>
{
  typedef _Res result_type;
};
template <typename _Res>
struct _Weak_result_type_impl<_Res(...)>
{
  typedef _Res result_type;
};

template <typename _Res>
struct _Weak_result_type_impl<_Res(&)()>
{
  typedef _Res result_type;
};

template <typename _Res>
struct _Weak_result_type_impl<_Res(*)()>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res _Class::*>
{
  typedef _Res &result_type;
};

template <typename _Tp>
struct _Weak_result_type_impl<reference_wrapper<_Tp> >
    : public _Weak_result_type_impl<_Tp>
{
};

template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)(...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)(...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)(...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)(...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, ...) const volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, ...)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, ...) const>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, ...) volatile>
{
  typedef _Res result_type;
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, ...) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)()>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)() const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)() volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class>
struct _Weak_result_type_impl<_Res (_Class::*)() const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1>
struct _Weak_result_type_impl<_Res(_A1)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1>
struct _Weak_result_type_impl<_Res(_A1, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1>
struct _Weak_result_type_impl<_Res(&)(_A1)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1>
struct _Weak_result_type_impl<_Res(*)(_A1)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res(_A1, _A2)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res(_A1, _A2, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3, _A4)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3, _A4)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3, _A4, _A5)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3, _A4, _A5)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
{
  typedef _Res result_type;
};
template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, ...)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res(&)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res(*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile>
{
  typedef _Res result_type;
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Weak_result_type_impl<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile>
{
  typedef _Res result_type;
};

template <typename _Functor>
struct _Weak_result_type
    : public _Weak_result_type_impl<typename remove_cv<_Functor>::type>
{
};

template <typename _Tp>
class _Weak_has_helper
{
  template <typename _Up>
  static char
  __test(typename remove_reference<
             typename _Weak_result_type<_Up>::result_type>::type *);

  template <typename _Up>
  static char (&__test(...))[2];

public:
  static const bool value = sizeof(__test<_Tp>(0)) == sizeof(char);
};

template <typename _Tp>
struct _Weak_has
    : public integral_constant<
          bool, _Weak_has_helper<typename remove_cv<_Tp>::type>::value>
{
};

template <typename _Tp, bool = _Weak_has<_Tp>::value>
struct _Weak_result_type_or_void
{
  typedef void type;
};

template <typename _Tp>
struct _Weak_result_type_or_void<_Tp, true>
{
  typedef typename _Weak_result_type<typename remove_cv<_Tp>::type>::result_type
      type;
};

template <typename _Signature>
struct result_of;

template <bool, typename _F>
struct result_of_weak_base
{
};

template <typename _F>
struct result_of_weak_base<true, _F>
{
  typedef typename _Weak_result_type<_F>::result_type type;
};

template <typename _F>
struct result_of<_F()>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1>
struct result_of<_F(_A1)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2>
struct result_of<_F(_A1, _A2)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3>
struct result_of<_F(_A1, _A2, _A3)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3, typename _A4>
struct result_of<_F(_A1, _A2, _A3, _A4)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct result_of<_F(_A1, _A2, _A3, _A4, _A5)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct result_of<_F(_A1, _A2, _A3, _A4, _A5, _A6)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct result_of<_F(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

template <typename _F, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct result_of<_F(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
    : public result_of_weak_base<
          _Weak_has<typename remove_reference<_F>::type>::value,
          typename remove_reference<_F>::type>
{
};

}
}

using detail::functional::result_of;

}

#endif
