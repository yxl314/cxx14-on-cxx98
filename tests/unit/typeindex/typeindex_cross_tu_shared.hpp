#ifndef CXX14_TESTS_TYPEINDEX_CROSS_TU_SHARED_HPP
#define CXX14_TESTS_TYPEINDEX_CROSS_TU_SHARED_HPP 1

#include <cstddef>
#include <typeinfo>

struct cross_tu_shared_type
{
  int value;
};

const std::type_info* cross_tu_hidden_type_tu1();
const std::type_info* cross_tu_local_class_type_tu2();
const std::type_info* cross_tu_shared_type_tu1();
const char* cross_tu_shared_type_name_tu1();
std::size_t cross_tu_shared_type_hash_tu1();
std::size_t cross_tu_shared_type_hash_tu2();
void namespace_helper_hidden_type();

#endif
