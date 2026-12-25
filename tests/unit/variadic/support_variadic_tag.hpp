#ifndef CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TAG_HPP
#define CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TAG_HPP

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/move/move.hpp>

namespace vtest
{

inline int& payload_copy_count()
{
  static int count = 0;
  return count;
}

inline void reset_payload_copy_count() { payload_copy_count() = 0; }

struct Payload
{
  Payload() : value(0), moved(false) {}

  Payload(const Payload& other) : value(other.value), moved(other.moved)
  {
    ++payload_copy_count();
  }

  int value;
  bool moved;
};

struct TagConsumer
{
  explicit TagConsumer(const cxx14::tag<Payload>& t) : pointer(&t.get())
  {
    t.get().moved = true;
  }

  Payload* pointer;
};

struct ThrowingTagConsumer
{
  explicit ThrowingTagConsumer(const cxx14::tag<Payload>&) { throw 7; }
};

}

#endif
