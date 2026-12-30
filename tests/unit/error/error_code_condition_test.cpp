// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cerrno>
#include <string>

#include "unit/error/support_error_categories.hpp"

namespace
{

enum code_enum
{
  code_seven = 7
};

enum condition_enum
{
  condition_nine = 9
};

inline cxx14::error_code make_error_code(code_enum __value)
{
  return cxx14::error_code(static_cast<int>(__value), cxx14::generic_category());
}

inline cxx14::error_condition make_error_condition(condition_enum __value)
{
  return cxx14::error_condition(static_cast<int>(__value), cxx14::generic_category());
}

struct errc_mapping
{
  int errc_value;
  int errno_value;
};

const errc_mapping errc_mappings[] =
{
#ifdef EAFNOSUPPORT
  { static_cast<int>(cxx14::errc::address_family_not_supported), EAFNOSUPPORT },
#endif
#ifdef EADDRINUSE
  { static_cast<int>(cxx14::errc::address_in_use), EADDRINUSE },
#endif
#ifdef EADDRNOTAVAIL
  { static_cast<int>(cxx14::errc::address_not_available), EADDRNOTAVAIL },
#endif
#ifdef EISCONN
  { static_cast<int>(cxx14::errc::already_connected), EISCONN },
#endif
  { static_cast<int>(cxx14::errc::argument_list_too_long), E2BIG },
  { static_cast<int>(cxx14::errc::argument_out_of_domain), EDOM },
  { static_cast<int>(cxx14::errc::bad_address), EFAULT },
  { static_cast<int>(cxx14::errc::bad_file_descriptor), EBADF },
  { static_cast<int>(cxx14::errc::broken_pipe), EPIPE },
#ifdef ECONNABORTED
  { static_cast<int>(cxx14::errc::connection_aborted), ECONNABORTED },
#endif
#ifdef EALREADY
  { static_cast<int>(cxx14::errc::connection_already_in_progress), EALREADY },
#endif
#ifdef ECONNREFUSED
  { static_cast<int>(cxx14::errc::connection_refused), ECONNREFUSED },
#endif
#ifdef ECONNRESET
  { static_cast<int>(cxx14::errc::connection_reset), ECONNRESET },
#endif
  { static_cast<int>(cxx14::errc::cross_device_link), EXDEV },
#ifdef EDESTADDRREQ
  { static_cast<int>(cxx14::errc::destination_address_required), EDESTADDRREQ },
#endif
  { static_cast<int>(cxx14::errc::device_or_resource_busy), EBUSY },
  { static_cast<int>(cxx14::errc::directory_not_empty), ENOTEMPTY },
  { static_cast<int>(cxx14::errc::executable_format_error), ENOEXEC },
  { static_cast<int>(cxx14::errc::file_exists), EEXIST },
  { static_cast<int>(cxx14::errc::file_too_large), EFBIG },
  { static_cast<int>(cxx14::errc::filename_too_long), ENAMETOOLONG },
  { static_cast<int>(cxx14::errc::function_not_supported), ENOSYS },
#ifdef EHOSTUNREACH
  { static_cast<int>(cxx14::errc::host_unreachable), EHOSTUNREACH },
#endif
  { static_cast<int>(cxx14::errc::illegal_byte_sequence), EILSEQ },
  { static_cast<int>(cxx14::errc::inappropriate_io_control_operation), ENOTTY },
  { static_cast<int>(cxx14::errc::interrupted), EINTR },
  { static_cast<int>(cxx14::errc::invalid_argument), EINVAL },
  { static_cast<int>(cxx14::errc::invalid_seek), ESPIPE },
  { static_cast<int>(cxx14::errc::io_error), EIO },
  { static_cast<int>(cxx14::errc::is_a_directory), EISDIR },
#ifdef EMSGSIZE
  { static_cast<int>(cxx14::errc::message_size), EMSGSIZE },
#endif
#ifdef ENETDOWN
  { static_cast<int>(cxx14::errc::network_down), ENETDOWN },
#endif
#ifdef ENETRESET
  { static_cast<int>(cxx14::errc::network_reset), ENETRESET },
#endif
#ifdef ENETUNREACH
  { static_cast<int>(cxx14::errc::network_unreachable), ENETUNREACH },
#endif
#ifdef ENOBUFS
  { static_cast<int>(cxx14::errc::no_buffer_space), ENOBUFS },
#endif
  { static_cast<int>(cxx14::errc::no_child_process), ECHILD },
  { static_cast<int>(cxx14::errc::no_lock_available), ENOLCK },
  { static_cast<int>(cxx14::errc::no_message), ENOMSG },
#ifdef ENOPROTOOPT
  { static_cast<int>(cxx14::errc::no_protocol_option), ENOPROTOOPT },
#endif
  { static_cast<int>(cxx14::errc::no_space_on_device), ENOSPC },
  { static_cast<int>(cxx14::errc::no_such_device_or_address), ENXIO },
  { static_cast<int>(cxx14::errc::no_such_device), ENODEV },
  { static_cast<int>(cxx14::errc::no_such_file_or_directory), ENOENT },
  { static_cast<int>(cxx14::errc::no_such_process), ESRCH },
  { static_cast<int>(cxx14::errc::not_a_directory), ENOTDIR },
#ifdef ENOTSOCK
  { static_cast<int>(cxx14::errc::not_a_socket), ENOTSOCK },
#endif
#ifdef ENOTCONN
  { static_cast<int>(cxx14::errc::not_connected), ENOTCONN },
#endif
  { static_cast<int>(cxx14::errc::not_enough_memory), ENOMEM },
#ifdef EINPROGRESS
  { static_cast<int>(cxx14::errc::operation_in_progress), EINPROGRESS },
#endif
  { static_cast<int>(cxx14::errc::operation_not_permitted), EPERM },
#ifdef EOPNOTSUPP
  { static_cast<int>(cxx14::errc::operation_not_supported), EOPNOTSUPP },
#endif
#ifdef EWOULDBLOCK
  { static_cast<int>(cxx14::errc::operation_would_block), EWOULDBLOCK },
#endif
  { static_cast<int>(cxx14::errc::permission_denied), EACCES },
#ifdef EPROTONOSUPPORT
  { static_cast<int>(cxx14::errc::protocol_not_supported), EPROTONOSUPPORT },
#endif
  { static_cast<int>(cxx14::errc::read_only_file_system), EROFS },
  { static_cast<int>(cxx14::errc::resource_deadlock_would_occur), EDEADLK },
  { static_cast<int>(cxx14::errc::resource_unavailable_try_again), EAGAIN },
  { static_cast<int>(cxx14::errc::result_out_of_range), ERANGE },
  { static_cast<int>(cxx14::errc::timed_out), ETIMEDOUT },
  { static_cast<int>(cxx14::errc::too_many_files_open_in_system), ENFILE },
  { static_cast<int>(cxx14::errc::too_many_files_open), EMFILE },
  { static_cast<int>(cxx14::errc::too_many_links), EMLINK },
  { static_cast<int>(cxx14::errc::too_many_symbolic_link_levels), ELOOP },
  { static_cast<int>(cxx14::errc::wrong_protocol_type), EPROTOTYPE }
};

const int errc_mapping_count = static_cast<int>(sizeof(errc_mappings) / sizeof(errc_mappings[0]));

}

namespace cxx14
{

template <>
struct is_error_code_enum<code_enum> : public true_type
{
};

template <>
struct is_error_condition_enum<condition_enum> : public true_type
{
};

}

TEST(ErrorCode, ErrcConstantsMatchErrno)
{
  EXPECT_EQ(64, errc_mapping_count);
  for (int i = 0; i < errc_mapping_count; ++i)
    {
      EXPECT_EQ(errc_mappings[i].errno_value, errc_mappings[i].errc_value);
    }
}

TEST(ErrorCode, TraitsAndCustomEnumConversion)
{
  EXPECT_FALSE((cxx14::is_error_code_enum<int>::value));
  EXPECT_FALSE((cxx14::is_error_condition_enum<int>::value));
  EXPECT_TRUE((cxx14::is_error_condition_enum<cxx14::errc>::value));
  EXPECT_FALSE((cxx14::is_error_code_enum<cxx14::errc>::value));
  EXPECT_FALSE((cxx14::is_error_code_enum<cxx14::errc::_enum>::value));
  EXPECT_TRUE((cxx14::is_error_condition_enum<cxx14::errc::_enum>::value));

  EXPECT_TRUE((cxx14::is_error_code_enum<code_enum>::value));
  EXPECT_FALSE((cxx14::is_error_condition_enum<code_enum>::value));
  EXPECT_FALSE((cxx14::is_error_code_enum<condition_enum>::value));
  EXPECT_TRUE((cxx14::is_error_condition_enum<condition_enum>::value));

  cxx14::error_code custom_code = code_seven;
  EXPECT_EQ(7, custom_code.value());
  EXPECT_TRUE(&custom_code.category() == &cxx14::generic_category());

  cxx14::error_condition custom_condition = condition_nine;
  EXPECT_EQ(9, custom_condition.value());
  EXPECT_TRUE(&custom_condition.category() == &cxx14::generic_category());
}

TEST(ErrorCode, MakeErrorCodeAndConditionFromErrc)
{
  const cxx14::error_code code = cxx14::make_error_code(cxx14::errc::invalid_argument);
  EXPECT_EQ(EINVAL, code.value());
  EXPECT_TRUE(&code.category() == &cxx14::generic_category());
  EXPECT_STREQ("generic", code.category().name());
  EXPECT_TRUE(code == cxx14::error_code(EINVAL, cxx14::generic_category()));

  const cxx14::error_condition condition =
    cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory);
  EXPECT_EQ(ENOENT, condition.value());
  EXPECT_TRUE(&condition.category() == &cxx14::generic_category());
  EXPECT_STREQ("generic", condition.category().name());
  EXPECT_TRUE(condition == cxx14::error_condition(ENOENT, cxx14::generic_category()));
}

TEST(ErrorCode, ErrcValueInitMakeHelpersCxx98)
{
  cxx14::errc zero = cxx14::errc();
  const cxx14::error_code code = cxx14::make_error_code(zero);
  EXPECT_EQ(0, code.value());
  EXPECT_TRUE(&code.category() == &cxx14::generic_category());

  const cxx14::error_condition condition = cxx14::make_error_condition(zero);
  EXPECT_EQ(0, condition.value());
  EXPECT_TRUE(&condition.category() == &cxx14::generic_category());

  cxx14::error_condition from_value_init = cxx14::errc();
  EXPECT_EQ(0, from_value_init.value());
  EXPECT_TRUE(&from_value_init.category() == &cxx14::generic_category());

  cxx14::error_condition assigned;
  assigned = cxx14::errc();
  EXPECT_EQ(0, assigned.value());
  EXPECT_TRUE(&assigned.category() == &cxx14::generic_category());

  EXPECT_TRUE(cxx14::error_condition(cxx14::errc()) ==
              cxx14::error_condition(0, cxx14::generic_category()));
  EXPECT_TRUE(cxx14::error_condition(cxx14::errc::_enum(0)) ==
              cxx14::error_condition(cxx14::errc()));
}

TEST(ErrorCode, ErrorCodeConstructionAndObservers)
{
  cxx14::error_code defaulted;
  EXPECT_EQ(0, defaulted.value());
  EXPECT_TRUE(&defaulted.category() == &cxx14::system_category());
  EXPECT_FALSE(defaulted);
  EXPECT_FALSE(defaulted.message().empty());

  cxx14::error_code custom(5, cxx14_test_error::alternate_category());
  EXPECT_EQ(5, custom.value());
  EXPECT_TRUE(&custom.category() == &cxx14_test_error::alternate_category());
  EXPECT_TRUE(custom);
  EXPECT_EQ("alternate:5", custom.message());
  EXPECT_TRUE(custom.default_error_condition() ==
              cxx14::error_condition(5, cxx14_test_error::alternate_category()));

  cxx14::error_code generic_code(ENOENT, cxx14::generic_category());
  EXPECT_TRUE(generic_code.default_error_condition() ==
              cxx14::error_condition(ENOENT, cxx14::generic_category()));

  cxx14::error_code system_code(ENOENT, cxx14::system_category());
  EXPECT_TRUE(system_code.default_error_condition() ==
              cxx14::error_condition(ENOENT, cxx14::generic_category()));
}

TEST(ErrorCode, ErrorCodeAssignClearAndEnum)
{
  cxx14::error_code code(1, cxx14_test_error::alternate_category());
  code.assign(2, cxx14::generic_category());
  EXPECT_EQ(2, code.value());
  EXPECT_TRUE(&code.category() == &cxx14::generic_category());

  code.clear();
  EXPECT_EQ(0, code.value());
  EXPECT_TRUE(&code.category() == &cxx14::system_category());
  EXPECT_FALSE(code);

  cxx14::error_code assigned;
  assigned = code_seven;
  EXPECT_EQ(7, assigned.value());
  EXPECT_TRUE(&assigned.category() == &cxx14::generic_category());

  cxx14::error_code constructed = code_seven;
  EXPECT_EQ(7, constructed.value());
  EXPECT_TRUE(constructed == assigned);
}

TEST(ErrorCode, ErrorConditionConstructionAndObservers)
{
  cxx14::error_condition defaulted;
  EXPECT_EQ(0, defaulted.value());
  EXPECT_TRUE(&defaulted.category() == &cxx14::generic_category());
  EXPECT_FALSE(defaulted);
  EXPECT_FALSE(defaulted.message().empty());

  cxx14::error_condition custom(5, cxx14_test_error::alternate_category());
  EXPECT_EQ(5, custom.value());
  EXPECT_TRUE(&custom.category() == &cxx14_test_error::alternate_category());
  EXPECT_TRUE(custom);
  EXPECT_EQ("alternate:5", custom.message());

  cxx14::error_condition from_errc = cxx14::errc::invalid_argument;
  EXPECT_EQ(EINVAL, from_errc.value());
  EXPECT_TRUE(&from_errc.category() == &cxx14::generic_category());

  from_errc.assign(3, cxx14_test_error::alternate_category());
  EXPECT_EQ(3, from_errc.value());
  EXPECT_TRUE(&from_errc.category() == &cxx14_test_error::alternate_category());

  from_errc.clear();
  EXPECT_EQ(0, from_errc.value());
  EXPECT_TRUE(&from_errc.category() == &cxx14::generic_category());
  EXPECT_FALSE(from_errc);

  cxx14::error_condition assigned;
  assigned = condition_nine;
  EXPECT_EQ(9, assigned.value());
  EXPECT_TRUE(&assigned.category() == &cxx14::generic_category());
}

TEST(ErrorCode, SafeBoolBoundaries)
{
  cxx14::error_code zero;
  EXPECT_FALSE(zero);
  EXPECT_TRUE(!zero);
  bool implicit_zero = zero;
  EXPECT_FALSE(implicit_zero);

  cxx14::error_code nonzero(1, cxx14::generic_category());
  EXPECT_TRUE(nonzero);
  EXPECT_FALSE(!nonzero);
  bool implicit_nonzero = nonzero;
  EXPECT_TRUE(implicit_nonzero);

  cxx14::error_code::_Bool_type member = nonzero;
  EXPECT_TRUE(member != 0);
  (nonzero.*member)();
  EXPECT_TRUE(cxx14::error_code::_Bool_type(zero) == 0);

  cxx14::error_condition zero_condition;
  EXPECT_FALSE(zero_condition);
  EXPECT_TRUE(!zero_condition);
  cxx14::error_condition nonzero_condition(1, cxx14::generic_category());
  EXPECT_TRUE(nonzero_condition);
  cxx14::error_condition::_Bool_type condition_member = nonzero_condition;
  EXPECT_TRUE(condition_member != 0);
  (nonzero_condition.*condition_member)();
  EXPECT_TRUE(cxx14::error_condition::_Bool_type(zero_condition) == 0);
}

TEST(ErrorCode, ComparisonBranchCoverage)
{
  const cxx14::error_category &generic = cxx14::generic_category();
  const cxx14::error_category &alternate = cxx14_test_error::alternate_category();
  const cxx14::error_category &other = cxx14_test_error::other_category();
  const bool alternate_before_other = alternate < other;

  EXPECT_TRUE(cxx14::error_code(5, generic) == cxx14::error_code(5, generic));
  EXPECT_FALSE(cxx14::error_code(5, generic) == cxx14::error_code(6, generic));
  EXPECT_FALSE(cxx14::error_code(5, generic) == cxx14::error_code(5, alternate));
  EXPECT_FALSE(cxx14::error_code(5, generic) != cxx14::error_code(5, generic));

  EXPECT_TRUE(cxx14::error_code(5, generic) < cxx14::error_code(6, generic));
  EXPECT_FALSE(cxx14::error_code(6, generic) < cxx14::error_code(5, generic));
  EXPECT_FALSE(cxx14::error_code(5, generic) < cxx14::error_code(5, generic));
  EXPECT_EQ(alternate_before_other, cxx14::error_code(5, alternate) < cxx14::error_code(5, other));
  EXPECT_EQ(!alternate_before_other, cxx14::error_code(5, other) < cxx14::error_code(5, alternate));

  EXPECT_TRUE(cxx14::error_code(EINVAL, generic) == cxx14::error_condition(EINVAL, generic));
  EXPECT_TRUE(cxx14::error_code(ENOENT, cxx14::system_category()) ==
              cxx14::error_condition(ENOENT, cxx14::system_category()));
  EXPECT_FALSE(cxx14::error_code(ENOENT, generic) ==
               cxx14::error_condition(ENOENT, cxx14::system_category()));
  EXPECT_FALSE(cxx14::error_code(EINVAL, generic) != cxx14::error_condition(EINVAL, generic));

  EXPECT_TRUE(cxx14::error_condition(EINVAL, generic) == cxx14::error_code(EINVAL, generic));
  EXPECT_TRUE(cxx14::error_condition(ENOENT, cxx14::system_category()) ==
              cxx14::error_code(ENOENT, cxx14::system_category()));
  EXPECT_FALSE(cxx14::error_condition(ENOENT, cxx14::system_category()) ==
               cxx14::error_code(ENOENT, generic));
  EXPECT_FALSE(cxx14::error_condition(EINVAL, generic) != cxx14::error_code(EINVAL, generic));

  EXPECT_TRUE(cxx14::error_condition(5, generic) == cxx14::error_condition(5, generic));
  EXPECT_FALSE(cxx14::error_condition(5, generic) == cxx14::error_condition(6, generic));
  EXPECT_FALSE(cxx14::error_condition(5, generic) == cxx14::error_condition(5, alternate));
  EXPECT_FALSE(cxx14::error_condition(5, generic) != cxx14::error_condition(5, generic));

  EXPECT_TRUE(cxx14::error_condition(5, generic) < cxx14::error_condition(6, generic));
  EXPECT_FALSE(cxx14::error_condition(6, generic) < cxx14::error_condition(5, generic));
  EXPECT_FALSE(cxx14::error_condition(5, generic) < cxx14::error_condition(5, generic));
  EXPECT_EQ(alternate_before_other,
            cxx14::error_condition(5, alternate) < cxx14::error_condition(5, other));
  EXPECT_EQ(!alternate_before_other,
            cxx14::error_condition(5, other) < cxx14::error_condition(5, alternate));
}

TEST(ErrorCode, KnownBugSystemCategoryEquivalentCode)
{
  EXPECT_FALSE(cxx14::system_category().equivalent(
                 cxx14::error_code(ENOENT, cxx14::generic_category()), ENOENT));
  EXPECT_FALSE(cxx14::system_category().equivalent(
                 cxx14::error_code(ENOENT, cxx14::system_category()), EINVAL));
  EXPECT_TRUE(cxx14::system_category().equivalent(
                cxx14::error_code(ENOENT, cxx14::system_category()), ENOENT));

  EXPECT_FALSE(cxx14::error_code(ENOENT, cxx14::generic_category()) ==
               cxx14::error_condition(ENOENT, cxx14::system_category()));
  EXPECT_TRUE(cxx14::error_code(ENOENT, cxx14::system_category()) ==
              cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory));
}
