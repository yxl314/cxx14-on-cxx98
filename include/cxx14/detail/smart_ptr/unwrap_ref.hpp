#ifndef CXX14_DETAIL_SMART_PTR_UNWRAP_REF_HPP
#define CXX14_DETAIL_SMART_PTR_UNWRAP_REF_HPP 1

#include <cxx14/detail/platform/compiler/version.hpp>

namespace cxx14
{

template <typename _Tp>
class reference_wrapper;

namespace detail
{
namespace smart_ptr
{

template <typename _Tp>
class _Ref_arg
{
public:
  explicit _Ref_arg(_Tp& __t) : _M_p(&__t) { }

  operator _Tp&() const { return *_M_p; }

private:
  _Tp *_M_p;
};

#if CXX14_COMPILER_MSVC
# pragma warning(push)
# pragma warning(disable: 4180)
#endif
template <typename _A>
struct _Unwrap_ref
{
  typedef _A type;

  static const _A &
  apply(const _A &__a)
  {
    return __a;
  }
};

#if CXX14_COMPILER_MSVC
# pragma warning(pop)
#endif
template <typename _Tp>
struct _Unwrap_ref<reference_wrapper<_Tp> >
{
  typedef _Ref_arg<_Tp> type;

  static type
  apply(const reference_wrapper<_Tp> &__r)
  {
    return type(__r.get());
  }
};

}
}
}

#endif
