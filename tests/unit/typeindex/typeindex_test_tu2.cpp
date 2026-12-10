// typeindex 跨 TU 契约辅助 TU 2（链接进 typeindex_test.cpp 目标，不单独注册）。

#include "unit/typeindex/typeindex_cross_tu_shared.hpp"

#include <cstddef>
#include <typeinfo>

#include <cxx14/typeindex/typeindex.hpp>

const std::type_info* cross_tu_local_class_type_tu2()
{
  struct function_local { int y; };
  return &typeid(function_local);
}

std::size_t cross_tu_shared_type_hash_tu2()
{
  return cxx14::type_index(typeid(cross_tu_shared_type)).hash_code();
}
