#include <cxx14/cxx14.hpp>

struct umbrella_neg_final_nested final : cxx14::nested_exception
{
};

struct umbrella_neg_derived_nested : umbrella_neg_final_nested {};
