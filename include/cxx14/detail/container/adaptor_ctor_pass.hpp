#ifndef CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP
#define CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP 1

namespace cxx14
{

template<typename _Tp, typename _Sequence>
class queue;
template<typename _Tp, typename _Sequence>
class stack;
template<typename _Tp, typename _Sequence, typename _Compare>
class priority_queue;

namespace detail
{
namespace container
{

struct __adaptor_ctor_pass
{
  __adaptor_ctor_pass(const __adaptor_ctor_pass &) { }

 private:
  __adaptor_ctor_pass() { }
  template<typename _Tp, typename _Sequence>
  friend class ::cxx14::queue;
  template<typename _Tp, typename _Sequence>
  friend class ::cxx14::stack;
  template<typename _Tp, typename _Sequence, typename _Compare>
  friend class ::cxx14::priority_queue;
};

}
}
}

#endif
