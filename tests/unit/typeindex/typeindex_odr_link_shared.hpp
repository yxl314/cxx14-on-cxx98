#ifndef CXX14_TESTS_TYPEINDEX_ODR_LINK_SHARED_HPP
#define CXX14_TESTS_TYPEINDEX_ODR_LINK_SHARED_HPP 1

#include <cxx14/typeindex/typeindex.hpp>

#include <cstddef>
#include <typeinfo>

struct typeindex_odr_shared_type
{
  int value;
};

namespace typeindex_odr
{

typedef ::std::size_t (cxx14::type_index::*hash_code_member)() const;
typedef const char* (cxx14::type_index::*name_member)() const;
typedef bool (cxx14::type_index::*equality_member)(const cxx14::type_index&) const;
typedef ::std::size_t (cxx14::hash<cxx14::type_index>::*hash_fun_member)(
  const cxx14::type_index&) const;

hash_code_member hash_code_address_tu2();
name_member name_address_tu2();
equality_member equality_address_tu2();
hash_fun_member hash_fun_address_tu2();

const ::std::type_info* shared_type_info_tu2();
const cxx14::type_index shared_type_index_tu2();
const ::std::type_info* other_type_info_tu2();

}

#endif
