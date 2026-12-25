#include <cxx14/error/error.hpp>

struct neg_final_noncopyable final
{
  neg_final_noncopyable() {}
  neg_final_noncopyable(const neg_final_noncopyable &) = delete;
  neg_final_noncopyable &operator=(const neg_final_noncopyable &) = delete;
};

void neg_throw_final_noncopyable()
{
  cxx14::throw_with_nested(neg_final_noncopyable());
}
