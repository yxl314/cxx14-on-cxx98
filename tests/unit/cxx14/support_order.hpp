#ifndef CXX14_TEST_UNIT_CXX14_SUPPORT_ORDER_HPP
#define CXX14_TEST_UNIT_CXX14_SUPPORT_ORDER_HPP

#include <cstddef>
#include <typeinfo>

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14_test_order
{

inline int checksum()
{
  cxx14::vector<int> values;
  values.push_back(3);
  values.push_back(1);
  values.push_back(2);
  cxx14::sort(values.begin(), values.end());

  cxx14::unique_ptr<int> owner(new int(7));
  cxx14::tuple<int, int> pair = cxx14::make_tuple(values[0], *owner);
  cxx14::shared_ptr<int> total = cxx14::make_shared<int>(
    cxx14::get<0>(pair) + cxx14::get<1>(pair)
    + static_cast<int>(values.size()));
  return *total;
}

inline std::size_t vector_sizeof()
{
  return sizeof(cxx14::vector<int>);
}

inline const std::type_info *vector_type()
{
  return &typeid(cxx14::vector<int>);
}

int forward_checksum();
int reverse_checksum();
int umbrella_middle_checksum();
int aggregate_only_checksum();

std::size_t forward_vector_sizeof();
std::size_t reverse_vector_sizeof();
std::size_t umbrella_middle_vector_sizeof();
std::size_t aggregate_only_vector_sizeof();

const std::type_info *forward_vector_type();
const std::type_info *reverse_vector_type();
const std::type_info *umbrella_middle_vector_type();
const std::type_info *aggregate_only_vector_type();

const char *forward_version();
const char *reverse_version();
const char *umbrella_middle_version();

}

#endif
