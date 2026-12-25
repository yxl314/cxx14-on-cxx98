#ifndef CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TYPES_HPP
#define CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TYPES_HPP

#include <cxx14/variadic/variadic.hpp>

namespace vtest
{

template <typename T>
inline unsigned long meta_value(T v)
{
  return static_cast<unsigned long>(v);
}

template <typename T>
inline bool meta_bool(T v)
{
  return v != 0;
}

template <int N>
struct numbered
{
  enum
  {
    id = N
  };
};

template <int N, int I>
struct numbered_list_impl
{
  typedef cxx14::typelist<numbered<I>,
                          typename numbered_list_impl<N - 1, I + 1>::type> type;
};

template <int I>
struct numbered_list_impl<0, I>
{
  typedef cxx14::null_type type;
};

template <int N>
struct numbered_list
{
  typedef typename numbered_list_impl<N, 0>::type type;
};

typedef numbered_list<3>::type list3;
typedef numbered_list<8>::type list8;
typedef numbered_list<16>::type list16;
typedef numbered_list<64>::type list64;
typedef numbered_list<96>::type list96;

template <typename T>
struct storage
{
  union region
  {
    char bytes[sizeof(T)];
    void* pointer;
    long integer;
    double real;
    long double wide_real;
  } u;

  void* address() { return &u; }
};

}

#endif
