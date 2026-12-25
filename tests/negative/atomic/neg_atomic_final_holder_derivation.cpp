#include <cxx14/atomic/atomic.hpp>

struct atomic_neg_final_holder final
{
  cxx14::atomic<int> value;
};

struct atomic_neg_final_derived : atomic_neg_final_holder {};
