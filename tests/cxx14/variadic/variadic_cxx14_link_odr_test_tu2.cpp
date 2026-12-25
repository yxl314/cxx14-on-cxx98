#include "variadic_cxx14_link_shared.hpp"

namespace variadic_odr
{

const ::std::size_t* tuple_size_tl2_address_tu2()
{
  return &cxx14::tuple_size<tl2>::value;
}

const ::std::size_t* tuple_size_const_tl2_address_tu2()
{
  return &cxx14::tuple_size<const tl2>::value;
}

const ::std::size_t* tuple_size_volatile_tl2_address_tu2()
{
  return &cxx14::tuple_size<volatile tl2>::value;
}

const ::std::size_t* tuple_size_cv_tl2_address_tu2()
{
  return &cxx14::tuple_size<const volatile tl2>::value;
}

const bool* contains_int_address_tu2()
{
  return &cxx14::contains<tl2, int>::value;
}

const bool* contains_char_address_tu2()
{
  return &cxx14::contains<tl2, char>::value;
}

const bool* contains_cv_int_address_tu2()
{
  return &cxx14::contains<const tl2, int>::value;
}

const ::std::size_t* index_char_address_tu2()
{
  return &cxx14::index_of<tl2, char>::value;
}

const ::std::size_t* index_cv_char_address_tu2()
{
  return &cxx14::index_of<const tl2, char>::value;
}

const ::std::size_t* index_absent_npos_address_tu2()
{
  return &cxx14::index_of<tl2, long>::npos;
}

target* (*apply0_address_tu2())()
{
  return &cxx14::variadic::construct<target, cxx14::null_type>::apply;
}

target* (*in_place0_address_tu2())(void*)
{
  return &cxx14::variadic::construct<target, cxx14::null_type>::in_place;
}

target* (*apply2_address_tu2())(const int&, const char* const&)
{
  return &cxx14::variadic::construct<target, tl_ctor2>::apply;
}

target* (*in_place2_address_tu2())(void*, const int&, const char* const&)
{
  return &cxx14::variadic::construct<target, tl_ctor2>::in_place;
}

target* (*apply1_lvalue_address_tu2())(int&)
{
  return &cxx14::variadic::construct<target, tl1>::apply;
}

target* (*in_place1_lvalue_address_tu2())(void*, int&)
{
  return &cxx14::variadic::construct<target, tl1>::in_place;
}

eight* (*apply8_address_tu2())(
  const int&, const int&, const int&, const int&, const int&, const int&,
  const int&, const int&)
{
  return &cxx14::variadic::construct<eight, macro8>::apply;
}

tag_consumer* (*apply_tag_address_tu2())(const cxx14::tag<payload>&)
{
  return &cxx14::variadic::construct<tag_consumer, payload_tag_list>::apply;
}

}
