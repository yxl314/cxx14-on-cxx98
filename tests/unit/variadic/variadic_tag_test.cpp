#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_tag.hpp"
#include "unit/variadic/support_variadic_types.hpp"

namespace
{

typedef cxx14::typelist<cxx14::tag<vtest::Payload> > payload_tag_list;

}

TEST(VariadicTag, TagPassThroughPreservesIdentity)
{
  vtest::Payload payload;
  payload.value = 21;
  vtest::reset_payload_copy_count();

  vtest::TagConsumer* consumer =
    cxx14::variadic::construct<vtest::TagConsumer, payload_tag_list>::apply(
      cxx14::move(payload));

  EXPECT_EQ(&payload, consumer->pointer);
  EXPECT_EQ(21, consumer->pointer->value);
  EXPECT_EQ(0, vtest::payload_copy_count());
  delete consumer;
}

TEST(VariadicTag, TagConsumerOwnsMoveResponsibility)
{
  vtest::Payload payload;
  EXPECT_FALSE(payload.moved);

  vtest::TagConsumer* consumer =
    cxx14::variadic::construct<vtest::TagConsumer, payload_tag_list>::apply(
      cxx14::move(payload));

  EXPECT_TRUE(payload.moved);
  EXPECT_EQ(&payload, consumer->pointer);
  delete consumer;
}

TEST(VariadicTag, TagForwardedAsConstReference)
{
  typedef cxx14::variadic::construct<vtest::TagConsumer, payload_tag_list>
    tag_construct;
  EXPECT_TRUE((cxx14::is_same<tag_construct::param1,
                              const cxx14::tag<vtest::Payload>&>::value));

  vtest::Payload payload;
  payload.value = 5;
  vtest::storage<vtest::TagConsumer> storage;
  vtest::TagConsumer* consumer = tag_construct::in_place(storage.address(),
                                                          cxx14::move(payload));
  EXPECT_EQ(storage.address(), static_cast<void*>(consumer));
  EXPECT_EQ(&payload, consumer->pointer);
  EXPECT_EQ(0, vtest::payload_copy_count());
  consumer->~TagConsumer();

  typedef cxx14::typelist<cxx14::tag<vtest::Payload> > throwing_tag_list;
  EXPECT_THROW(
    (cxx14::variadic::construct<vtest::ThrowingTagConsumer, throwing_tag_list>::apply(
      cxx14::move(payload))),
    int);
}
