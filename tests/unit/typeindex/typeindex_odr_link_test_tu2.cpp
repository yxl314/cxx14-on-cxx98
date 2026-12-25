#include <cxx14/typeindex/typeindex.hpp>

#include <cstddef>
#include <typeinfo>

#include "unit/typeindex/typeindex_odr_link_shared.hpp"

namespace typeindex_odr
{

hash_code_member hash_code_address_tu2()
{
  return &cxx14::type_index::hash_code;
}

name_member name_address_tu2()
{
  return &cxx14::type_index::name;
}

equality_member equality_address_tu2()
{
  return &cxx14::type_index::operator==;
}

hash_fun_member hash_fun_address_tu2()
{
  return &cxx14::hash<cxx14::type_index>::operator();
}

const ::std::type_info* shared_type_info_tu2()
{
  return &typeid(typeindex_odr_shared_type);
}

const cxx14::type_index shared_type_index_tu2()
{
  return cxx14::type_index(typeid(typeindex_odr_shared_type));
}

const ::std::type_info* other_type_info_tu2()
{
  return &typeid(long);
}

}
