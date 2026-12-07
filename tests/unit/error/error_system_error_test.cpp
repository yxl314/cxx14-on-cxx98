/* ===========================================================================
 * error 模块契约测试：<system_error>（[syserr] C++14 19.5）
 *   error_category / error_code / error_condition / system_error / errc
 *   + 双标准 oracle 差分（oracle/error_system_error_stdref.cpp，C++14 std::）。
 *
 * 黑盒：只 include <cxx14/error/error.hpp>。
 * =========================================================================== */
#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

#include <cerrno>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string>

#include "error_system_error_cases.hpp"

namespace
{


int cxx14_code_stream_matches()
{
	std::ostringstream os;
	os << cxx14::error_code(5, cxx14::generic_category());
	return os.str() == "generic:5" ? 1 : 0;
}

int cxx14_system_error_what_is_message()
{
	cxx14::error_code ec(EINVAL, cxx14::generic_category());
	cxx14::system_error se(ec);
	return std::strcmp(se.what(), ec.message().c_str()) == 0 ? 1 : 0;
}

int cxx14_system_error_what_prefix()
{
	cxx14::error_code ec(EINVAL, cxx14::generic_category());
	cxx14::system_error se(ec, "ctx");
	return std::string(se.what()) == (std::string("ctx: ") + ec.message()) ? 1 : 0;
}

int cxx14_system_error_int_ctor_what()
{
	cxx14::system_error se(EINVAL, cxx14::generic_category(), "ctx");
	cxx14::error_code ec = se.code();
	return (ec.value() == EINVAL) && (ec.category() == cxx14::generic_category())
	       && (std::string(se.what()) == (std::string("ctx: ") + ec.message())) ? 1 : 0;
}

int cxx14_system_error_caught_as_runtime_error()
{
	cxx14::error_code ec(EINVAL, cxx14::generic_category());
	try { throw cxx14::system_error(ec); }
	catch (const std::runtime_error &) { return 1; }
	catch (...) { return 0; }
}



int local_code_clear()
{
	cxx14::error_code ec(5, cxx14::generic_category());
	ec.clear();
	return ec.value() == 0 && ec.category() == cxx14::system_category() ? 1 : 0;
}

int local_code_assign()
{
	cxx14::error_code ec;
	ec.assign(7, cxx14::system_category());
	return ec.value() == 7 && ec.category() == cxx14::system_category() ? 1 : 0;
}

int local_cond_clear()
{
	cxx14::error_condition ec(5, cxx14::system_category());
	ec.clear();
	return ec.value() == 0 && ec.category() == cxx14::generic_category() ? 1 : 0;
}

int local_cond_assign()
{
	cxx14::error_condition ec;
	ec.assign(7, cxx14::system_category());
	return ec.value() == 7 && ec.category() == cxx14::system_category() ? 1 : 0;
}

int local_code_default_condition_generic()
{
	cxx14::error_code ec(EINVAL, cxx14::generic_category());
	cxx14::error_condition c = ec.default_error_condition();
	return c.value() == EINVAL && c.category() == cxx14::generic_category() ? 1 : 0;
}

int local_system_default_condition_generic()
{
	cxx14::error_condition c = cxx14::system_category().default_error_condition(ENOENT);
	return c.value() == ENOENT && c.category() == cxx14::generic_category() ? 1 : 0;
}

int local_code_order_diff_categories_total()
{
	cxx14::error_code a(5, cxx14::generic_category());
	cxx14::error_code b(5, cxx14::system_category());
	return ((a < b) != (b < a)) ? 1 : 0;
}

int local_system_error_code_accessor()
{
	cxx14::error_code ec(EINVAL, cxx14::generic_category());
	cxx14::system_error se(ec);
	return se.code() == ec ? 1 : 0;
}

#define ERR_LOCAL(name, expr) { #name, (int)(expr) },
static const ERR_SE_CASE err_se_local_cases[] = {
	ERR_LOCAL(errc_address_family_not_supported, ((int)cxx14::errc::address_family_not_supported) == ((int)EAFNOSUPPORT))
	ERR_LOCAL(errc_address_in_use, ((int)cxx14::errc::address_in_use) == ((int)EADDRINUSE))
	ERR_LOCAL(errc_address_not_available, ((int)cxx14::errc::address_not_available) == ((int)EADDRNOTAVAIL))
	ERR_LOCAL(errc_already_connected, ((int)cxx14::errc::already_connected) == ((int)EISCONN))
	ERR_LOCAL(errc_argument_list_too_long, ((int)cxx14::errc::argument_list_too_long) == ((int)E2BIG))
	ERR_LOCAL(errc_argument_out_of_domain, ((int)cxx14::errc::argument_out_of_domain) == ((int)EDOM))
	ERR_LOCAL(errc_bad_address, ((int)cxx14::errc::bad_address) == ((int)EFAULT))
	ERR_LOCAL(errc_bad_file_descriptor, ((int)cxx14::errc::bad_file_descriptor) == ((int)EBADF))
#ifdef EBADMSG
	ERR_LOCAL(errc_bad_message, ((int)cxx14::errc::bad_message) == ((int)EBADMSG))
#endif
	ERR_LOCAL(errc_broken_pipe, ((int)cxx14::errc::broken_pipe) == ((int)EPIPE))
	ERR_LOCAL(errc_connection_aborted, ((int)cxx14::errc::connection_aborted) == ((int)ECONNABORTED))
	ERR_LOCAL(errc_connection_already_in_progress, ((int)cxx14::errc::connection_already_in_progress) == ((int)EALREADY))
	ERR_LOCAL(errc_connection_refused, ((int)cxx14::errc::connection_refused) == ((int)ECONNREFUSED))
	ERR_LOCAL(errc_connection_reset, ((int)cxx14::errc::connection_reset) == ((int)ECONNRESET))
	ERR_LOCAL(errc_cross_device_link, ((int)cxx14::errc::cross_device_link) == ((int)EXDEV))
	ERR_LOCAL(errc_destination_address_required, ((int)cxx14::errc::destination_address_required) == ((int)EDESTADDRREQ))
	ERR_LOCAL(errc_device_or_resource_busy, ((int)cxx14::errc::device_or_resource_busy) == ((int)EBUSY))
	ERR_LOCAL(errc_directory_not_empty, ((int)cxx14::errc::directory_not_empty) == ((int)ENOTEMPTY))
	ERR_LOCAL(errc_executable_format_error, ((int)cxx14::errc::executable_format_error) == ((int)ENOEXEC))
	ERR_LOCAL(errc_file_exists, ((int)cxx14::errc::file_exists) == ((int)EEXIST))
	ERR_LOCAL(errc_file_too_large, ((int)cxx14::errc::file_too_large) == ((int)EFBIG))
	ERR_LOCAL(errc_filename_too_long, ((int)cxx14::errc::filename_too_long) == ((int)ENAMETOOLONG))
	ERR_LOCAL(errc_function_not_supported, ((int)cxx14::errc::function_not_supported) == ((int)ENOSYS))
	ERR_LOCAL(errc_host_unreachable, ((int)cxx14::errc::host_unreachable) == ((int)EHOSTUNREACH))
#ifdef EIDRM
	ERR_LOCAL(errc_identifier_removed, ((int)cxx14::errc::identifier_removed) == ((int)EIDRM))
#endif
	ERR_LOCAL(errc_illegal_byte_sequence, ((int)cxx14::errc::illegal_byte_sequence) == ((int)EILSEQ))
	ERR_LOCAL(errc_inappropriate_io_control_operation, ((int)cxx14::errc::inappropriate_io_control_operation) == ((int)ENOTTY))
	ERR_LOCAL(errc_interrupted, ((int)cxx14::errc::interrupted) == ((int)EINTR))
	ERR_LOCAL(errc_invalid_argument, ((int)cxx14::errc::invalid_argument) == ((int)EINVAL))
	ERR_LOCAL(errc_invalid_seek, ((int)cxx14::errc::invalid_seek) == ((int)ESPIPE))
	ERR_LOCAL(errc_io_error, ((int)cxx14::errc::io_error) == ((int)EIO))
	ERR_LOCAL(errc_is_a_directory, ((int)cxx14::errc::is_a_directory) == ((int)EISDIR))
	ERR_LOCAL(errc_message_size, ((int)cxx14::errc::message_size) == ((int)EMSGSIZE))
	ERR_LOCAL(errc_network_down, ((int)cxx14::errc::network_down) == ((int)ENETDOWN))
	ERR_LOCAL(errc_network_reset, ((int)cxx14::errc::network_reset) == ((int)ENETRESET))
	ERR_LOCAL(errc_network_unreachable, ((int)cxx14::errc::network_unreachable) == ((int)ENETUNREACH))
	ERR_LOCAL(errc_no_buffer_space, ((int)cxx14::errc::no_buffer_space) == ((int)ENOBUFS))
	ERR_LOCAL(errc_no_child_process, ((int)cxx14::errc::no_child_process) == ((int)ECHILD))
#ifdef ENOLINK
	ERR_LOCAL(errc_no_link, ((int)cxx14::errc::no_link) == ((int)ENOLINK))
#endif
	ERR_LOCAL(errc_no_lock_available, ((int)cxx14::errc::no_lock_available) == ((int)ENOLCK))
#ifdef ENODATA
	ERR_LOCAL(errc_no_message_available, ((int)cxx14::errc::no_message_available) == ((int)ENODATA))
#endif
	ERR_LOCAL(errc_no_message, ((int)cxx14::errc::no_message) == ((int)ENOMSG))
	ERR_LOCAL(errc_no_protocol_option, ((int)cxx14::errc::no_protocol_option) == ((int)ENOPROTOOPT))
	ERR_LOCAL(errc_no_space_on_device, ((int)cxx14::errc::no_space_on_device) == ((int)ENOSPC))
#ifdef ENOSR
	ERR_LOCAL(errc_no_stream_resources, ((int)cxx14::errc::no_stream_resources) == ((int)ENOSR))
#endif
	ERR_LOCAL(errc_no_such_device_or_address, ((int)cxx14::errc::no_such_device_or_address) == ((int)ENXIO))
	ERR_LOCAL(errc_no_such_device, ((int)cxx14::errc::no_such_device) == ((int)ENODEV))
	ERR_LOCAL(errc_no_such_file_or_directory, ((int)cxx14::errc::no_such_file_or_directory) == ((int)ENOENT))
	ERR_LOCAL(errc_no_such_process, ((int)cxx14::errc::no_such_process) == ((int)ESRCH))
	ERR_LOCAL(errc_not_a_directory, ((int)cxx14::errc::not_a_directory) == ((int)ENOTDIR))
	ERR_LOCAL(errc_not_a_socket, ((int)cxx14::errc::not_a_socket) == ((int)ENOTSOCK))
#ifdef ENOSTR
	ERR_LOCAL(errc_not_a_stream, ((int)cxx14::errc::not_a_stream) == ((int)ENOSTR))
#endif
	ERR_LOCAL(errc_not_connected, ((int)cxx14::errc::not_connected) == ((int)ENOTCONN))
	ERR_LOCAL(errc_not_enough_memory, ((int)cxx14::errc::not_enough_memory) == ((int)ENOMEM))
#ifdef ENOTSUP
	ERR_LOCAL(errc_not_supported, ((int)cxx14::errc::not_supported) == ((int)ENOTSUP))
#endif
#ifdef ECANCELED
	ERR_LOCAL(errc_operation_canceled, ((int)cxx14::errc::operation_canceled) == ((int)ECANCELED))
#endif
	ERR_LOCAL(errc_operation_in_progress, ((int)cxx14::errc::operation_in_progress) == ((int)EINPROGRESS))
	ERR_LOCAL(errc_operation_not_permitted, ((int)cxx14::errc::operation_not_permitted) == ((int)EPERM))
	ERR_LOCAL(errc_operation_not_supported, ((int)cxx14::errc::operation_not_supported) == ((int)EOPNOTSUPP))
	ERR_LOCAL(errc_operation_would_block, ((int)cxx14::errc::operation_would_block) == ((int)EWOULDBLOCK))
#ifdef EOWNERDEAD
	ERR_LOCAL(errc_owner_dead, ((int)cxx14::errc::owner_dead) == ((int)EOWNERDEAD))
#endif
	ERR_LOCAL(errc_permission_denied, ((int)cxx14::errc::permission_denied) == ((int)EACCES))
#ifdef EPROTO
	ERR_LOCAL(errc_protocol_error, ((int)cxx14::errc::protocol_error) == ((int)EPROTO))
#endif
	ERR_LOCAL(errc_protocol_not_supported, ((int)cxx14::errc::protocol_not_supported) == ((int)EPROTONOSUPPORT))
	ERR_LOCAL(errc_read_only_file_system, ((int)cxx14::errc::read_only_file_system) == ((int)EROFS))
	ERR_LOCAL(errc_resource_deadlock_would_occur, ((int)cxx14::errc::resource_deadlock_would_occur) == ((int)EDEADLK))
	ERR_LOCAL(errc_resource_unavailable_try_again, ((int)cxx14::errc::resource_unavailable_try_again) == ((int)EAGAIN))
	ERR_LOCAL(errc_result_out_of_range, ((int)cxx14::errc::result_out_of_range) == ((int)ERANGE))
#ifdef ENOTRECOVERABLE
	ERR_LOCAL(errc_state_not_recoverable, ((int)cxx14::errc::state_not_recoverable) == ((int)ENOTRECOVERABLE))
#endif
#ifdef ETIME
	ERR_LOCAL(errc_stream_timeout, ((int)cxx14::errc::stream_timeout) == ((int)ETIME))
#endif
#ifdef ETXTBSY
	ERR_LOCAL(errc_text_file_busy, ((int)cxx14::errc::text_file_busy) == ((int)ETXTBSY))
#endif
	ERR_LOCAL(errc_timed_out, ((int)cxx14::errc::timed_out) == ((int)ETIMEDOUT))
	ERR_LOCAL(errc_too_many_files_open_in_system, ((int)cxx14::errc::too_many_files_open_in_system) == ((int)ENFILE))
	ERR_LOCAL(errc_too_many_files_open, ((int)cxx14::errc::too_many_files_open) == ((int)EMFILE))
	ERR_LOCAL(errc_too_many_links, ((int)cxx14::errc::too_many_links) == ((int)EMLINK))
	ERR_LOCAL(errc_too_many_symbolic_link_levels, ((int)cxx14::errc::too_many_symbolic_link_levels) == ((int)ELOOP))
#ifdef EOVERFLOW
	ERR_LOCAL(errc_value_too_large, ((int)cxx14::errc::value_too_large) == ((int)EOVERFLOW))
#endif
	ERR_LOCAL(errc_wrong_protocol_type, ((int)cxx14::errc::wrong_protocol_type) == ((int)EPROTOTYPE))
	ERR_LOCAL(cat_generic_name, std::strcmp(cxx14::generic_category().name(), "generic") == 0)
	ERR_LOCAL(cat_system_name, std::strcmp(cxx14::system_category().name(), "system") == 0)
	ERR_LOCAL(cat_generic_same_object, &cxx14::generic_category() == &cxx14::generic_category())
	ERR_LOCAL(cat_system_same_object, &cxx14::system_category() == &cxx14::system_category())
	ERR_LOCAL(cat_generic_ne_system, cxx14::generic_category() != cxx14::system_category())
	ERR_LOCAL(cat_generic_eq_self, cxx14::generic_category() == cxx14::generic_category())
	ERR_LOCAL(cat_order_total, (cxx14::generic_category() < cxx14::system_category())
	                          || (cxx14::system_category() < cxx14::generic_category()))
	ERR_LOCAL(code_default_value, cxx14::error_code().value())
	ERR_LOCAL(code_default_category_system, cxx14::error_code().category() == cxx14::system_category())
	ERR_LOCAL(code_default_bool_false, cxx14::error_code() ? 0 : 1)
	ERR_LOCAL(code_clear, local_code_clear())
	ERR_LOCAL(code_assign, local_code_assign())
	ERR_LOCAL(code_message_nonempty, cxx14::error_code(ENOENT, cxx14::generic_category()).message().size() > 0)
	ERR_LOCAL(code_message_system_nonempty, cxx14::error_code(ENOENT, cxx14::system_category()).message().size() > 0)
	ERR_LOCAL(code_message_unknown_nonempty, cxx14::error_code(99999, cxx14::generic_category()).message().size() > 0)
	ERR_LOCAL(cond_default_value, cxx14::error_condition().value())
	ERR_LOCAL(cond_default_category_generic, cxx14::error_condition().category() == cxx14::generic_category())
	ERR_LOCAL(cond_default_bool_false, cxx14::error_condition() ? 0 : 1)
	ERR_LOCAL(cond_clear, local_cond_clear())
	ERR_LOCAL(cond_assign, local_cond_assign())
	ERR_LOCAL(make_code_errc_einval, cxx14::make_error_code(cxx14::errc::invalid_argument).value() == EINVAL)
	ERR_LOCAL(make_code_errc_generic, cxx14::make_error_code(cxx14::errc::invalid_argument).category() == cxx14::generic_category())
	ERR_LOCAL(make_code_errc_bool_true, cxx14::make_error_code(cxx14::errc::invalid_argument) ? 1 : 0)
	ERR_LOCAL(make_cond_errc_einval, cxx14::make_error_condition(cxx14::errc::invalid_argument).value() == EINVAL)
	ERR_LOCAL(make_cond_errc_generic, cxx14::make_error_condition(cxx14::errc::invalid_argument).category() == cxx14::generic_category())
	ERR_LOCAL(make_cond_errc_bool_true, cxx14::make_error_condition(cxx14::errc::invalid_argument) ? 1 : 0)
	ERR_LOCAL(code_default_condition_generic, local_code_default_condition_generic())
	ERR_LOCAL(system_default_condition_generic, local_system_default_condition_generic())
	ERR_LOCAL(code_eq_code_same, cxx14::error_code(5, cxx14::generic_category()) == cxx14::error_code(5, cxx14::generic_category()))
	ERR_LOCAL(code_eq_code_diff_value, cxx14::error_code(5, cxx14::generic_category()) != cxx14::error_code(6, cxx14::generic_category()))
	ERR_LOCAL(code_lt_same_category, cxx14::error_code(4, cxx14::generic_category()) < cxx14::error_code(5, cxx14::generic_category()))
	ERR_LOCAL(code_lt_equal_false, cxx14::error_code(5, cxx14::generic_category()) < cxx14::error_code(5, cxx14::generic_category()) ? 0 : 1)
	ERR_LOCAL(code_order_diff_categories_total, local_code_order_diff_categories_total())
	ERR_LOCAL(cond_eq_cond_same, cxx14::error_condition(5, cxx14::generic_category()) == cxx14::error_condition(5, cxx14::generic_category()))
	ERR_LOCAL(cond_ne_cond_diff, cxx14::error_condition(5, cxx14::generic_category()) != cxx14::error_condition(6, cxx14::generic_category()))
	ERR_LOCAL(cond_lt_same_category, cxx14::error_condition(4, cxx14::generic_category()) < cxx14::error_condition(5, cxx14::generic_category()))
	ERR_LOCAL(code_eq_cond_system_errno, cxx14::error_code(ENOENT, cxx14::system_category())
	                                     == cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory))
	ERR_LOCAL(cond_eq_code_system_errno, cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory)
	                                     == cxx14::error_code(ENOENT, cxx14::system_category()))
	ERR_LOCAL(code_eq_cond_same_category, cxx14::error_code(5, cxx14::generic_category())
	                                      == cxx14::error_condition(5, cxx14::generic_category()))
	ERR_LOCAL(code_ne_cond_diff_value, cxx14::error_code(5, cxx14::generic_category())
	                                   != cxx14::error_condition(6, cxx14::generic_category()))
	ERR_LOCAL(code_system_eq_cond_system, cxx14::error_code(5, cxx14::system_category())
	                                      == cxx14::error_condition(5, cxx14::system_category()))
	ERR_LOCAL(system_equivalent_cond, cxx14::system_category().equivalent(
		ENOENT, cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory)))
	ERR_LOCAL(system_equivalent_code, cxx14::system_category().equivalent(
		cxx14::error_code(ENOENT, cxx14::system_category()), ENOENT))
	ERR_LOCAL(generic_equivalent_cond, cxx14::generic_category().equivalent(
		ENOENT, cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory)))
	ERR_LOCAL(generic_equivalent_code, cxx14::generic_category().equivalent(
		cxx14::error_code(ENOENT, cxx14::generic_category()), ENOENT))
	ERR_LOCAL(generic_not_equivalent_code_wrong_category, cxx14::generic_category().equivalent(
		cxx14::error_code(ENOENT, cxx14::system_category()), ENOENT) ? 0 : 1)
	ERR_LOCAL(code_stream_matches, cxx14_code_stream_matches())
	ERR_LOCAL(system_error_what_is_message, cxx14_system_error_what_is_message())
	ERR_LOCAL(system_error_what_prefix, cxx14_system_error_what_prefix())
	ERR_LOCAL(system_error_int_ctor_what, cxx14_system_error_int_ctor_what())
	ERR_LOCAL(system_error_caught_as_runtime_error, cxx14_system_error_caught_as_runtime_error())
	ERR_LOCAL(system_error_code_accessor, local_system_error_code_accessor())
	ERR_LOCAL(is_error_code_enum_int_false, cxx14::is_error_code_enum<int>::value ? 0 : 1)
	ERR_LOCAL(is_error_condition_enum_int_false, cxx14::is_error_condition_enum<int>::value ? 0 : 1)
	ERR_LOCAL(is_error_condition_enum_errc_true, cxx14::is_error_condition_enum<cxx14::errc::_enum>::value ? 1 : 0)
	ERR_LOCAL(is_error_code_enum_errc_false, cxx14::is_error_code_enum<cxx14::errc::_enum>::value ? 0 : 1)
};

} // namespace

/* ===========================================================================
 * 以下：不经 oracle 的契约断言（自定义 category / 自定义 enum / 分支覆盖）。
 * =========================================================================== */

namespace
{

/* 只实现 name/message 的自定义 category：走 error_category 的虚函数默认实现。 */
class BaseOnlyCategory : public cxx14::error_category
{
 public:
	virtual const char *name() const throw() { return "base-only"; }
	virtual cxx14::string message(int __i) const { return cxx14::string("base-only:") + (char)('0' + (__i % 10)); }
};

/* 覆盖 default_error_condition / equivalent 的自定义 category。 */
class OverrideCategory : public cxx14::error_category
{
 public:
	virtual const char *name() const throw() { return "override"; }
	virtual cxx14::string message(int) const { return "override"; }
	virtual cxx14::error_condition default_error_condition(int __i) const throw()
	{
		if (__i == 5)
			return cxx14::error_condition(105, cxx14::generic_category());
		return cxx14::error_condition(__i, *this);
	}
	virtual bool equivalent(int __i, const cxx14::error_condition &__cond) const throw()
	{ return __i == 7 && __cond.value() == 700; }
	virtual bool equivalent(const cxx14::error_code &__code, int __i) const throw()
	{ return __code.value() == __i + 1000; }
};

} // namespace

TEST(ErrorSystemError, CategoryIdentityAndComparison)
{
	EXPECT_STREQ("generic", cxx14::generic_category().name());
	EXPECT_STREQ("system", cxx14::system_category().name());
	EXPECT_TRUE(&cxx14::generic_category() == &cxx14::generic_category());
	EXPECT_TRUE(&cxx14::system_category() == &cxx14::system_category());
	EXPECT_TRUE(cxx14::generic_category() != cxx14::system_category());
	EXPECT_TRUE(cxx14::generic_category() == cxx14::generic_category());
	EXPECT_FALSE(cxx14::generic_category() != cxx14::generic_category());
	EXPECT_TRUE((cxx14::generic_category() < cxx14::system_category())
	            || (cxx14::system_category() < cxx14::generic_category()));
	EXPECT_FALSE(cxx14::generic_category() < cxx14::generic_category());
	EXPECT_FALSE(cxx14::system_category() < cxx14::generic_category()
	             && cxx14::generic_category() < cxx14::system_category());

	BaseOnlyCategory cat1;
	BaseOnlyCategory cat2;
	BaseOnlyCategory &cat1_alias = cat1;
	EXPECT_TRUE(cat1 == cat1_alias);
	EXPECT_FALSE(cat1 != cat1_alias);
	EXPECT_TRUE(cat1 != cat2);
	EXPECT_TRUE((cat1 < cat2) || (cat2 < cat1));
	EXPECT_FALSE(cat1 < cat1);
	EXPECT_TRUE(cat1 != cxx14::generic_category());
	EXPECT_FALSE(cat1 == cxx14::generic_category());
}

TEST(ErrorSystemError, CategoryBaseVirtualDefaults)
{
	BaseOnlyCategory cat;
	EXPECT_STREQ("base-only", cat.name());
	EXPECT_EQ(cxx14::string("base-only:7"), cat.message(7));

	/* error_category::default_error_condition（虚函数默认实现） */
	cxx14::error_condition dc = cat.default_error_condition(9);
	EXPECT_EQ(9, dc.value());
	EXPECT_TRUE(dc.category() == cat);

	/* error_category::equivalent(int, error_condition) */
	EXPECT_TRUE(cat.equivalent(9, cxx14::error_condition(9, cat)));
	EXPECT_FALSE(cat.equivalent(9, cxx14::error_condition(8, cat)));

	/* error_category::equivalent(error_code, int) 的 && 各分支 */
	EXPECT_TRUE(cat.equivalent(cxx14::error_code(9, cat), 9));
	EXPECT_FALSE(cat.equivalent(cxx14::error_code(8, cat), 9));
	EXPECT_FALSE(cat.equivalent(cxx14::error_code(9, cxx14::generic_category()), 9));

	/* 经 error_code 的 default_error_condition/message 委托 */
	cxx14::error_code ec(9, cat);
	EXPECT_EQ(9, ec.default_error_condition().value());
	EXPECT_TRUE(ec.default_error_condition().category() == cat);
	EXPECT_EQ(cxx14::string("base-only:9"), ec.message());
}

TEST(ErrorSystemError, CategoryOverridesDispatched)
{
	OverrideCategory cat;
	cxx14::error_condition dc = cat.default_error_condition(5);
	EXPECT_EQ(105, dc.value());
	EXPECT_TRUE(dc.category() == cxx14::generic_category());
	EXPECT_EQ(6, cat.default_error_condition(6).value());

	cxx14::error_code mapped(5, cat);
	EXPECT_EQ(105, mapped.default_error_condition().value());

	/* operator==(error_code, error_condition) 通过 category().equivalent 分派 */
	EXPECT_TRUE(cxx14::error_condition(700, cxx14::generic_category())
	            == cxx14::error_code(7, cat));
	EXPECT_TRUE(cxx14::error_code(7, cat)
	            == cxx14::error_condition(700, cxx14::generic_category()));
	EXPECT_FALSE(cxx14::error_condition(701, cxx14::generic_category())
	             == cxx14::error_code(7, cat));
	/* equivalent(error_code, int) 覆盖：1000 偏移 */
	EXPECT_TRUE(cat.equivalent(cxx14::error_code(1009, cat), 9));
	EXPECT_FALSE(cat.equivalent(cxx14::error_code(1010, cat), 9));
}

enum UserCodeEnum
{
	user_code_one = 1,
	user_code_two = 2
};
enum UserCondEnum
{
	user_cond_one = 11,
	user_cond_two = 12
};

/* ADL：自定义 is_error_code_enum + make_error_code。1 张自定义 category 便于区分。 */
static cxx14::error_code make_error_code(UserCodeEnum __e)
{
	return cxx14::error_code(static_cast<int>(__e) + 100, cxx14::generic_category());
}
static cxx14::error_condition make_error_condition(UserCondEnum __e)
{
	return cxx14::error_condition(static_cast<int>(__e) + 200, cxx14::system_category());
}

namespace cxx14
{
template <>
struct is_error_code_enum<UserCodeEnum> : public true_type
{
};
template <>
struct is_error_condition_enum<UserCondEnum> : public true_type
{
};
} // namespace cxx14

TEST(ErrorSystemError, TraitsAndCustomEnumConversion)
{
	EXPECT_FALSE(cxx14::is_error_code_enum<int>::value);
	EXPECT_FALSE(cxx14::is_error_condition_enum<int>::value);
	EXPECT_TRUE(cxx14::is_error_condition_enum<cxx14::errc::_enum>::value);
	EXPECT_FALSE(cxx14::is_error_code_enum<cxx14::errc::_enum>::value);
	EXPECT_TRUE(cxx14::is_error_code_enum<UserCodeEnum>::value);
	EXPECT_TRUE(cxx14::is_error_condition_enum<UserCondEnum>::value);

	/* error_code 的模板转换构造/赋值（[syserr.errcode.constructors]/[syserr.errcode.modifiers]） */
	cxx14::error_code ec = user_code_one;
	EXPECT_EQ(101, ec.value());
	EXPECT_TRUE(ec.category() == cxx14::generic_category());
	ec = user_code_two;
	EXPECT_EQ(102, ec.value());

	cxx14::error_condition cond = user_cond_one;
	EXPECT_EQ(211, cond.value());
	EXPECT_TRUE(cond.category() == cxx14::system_category());
	cond = user_cond_two;
	EXPECT_EQ(212, cond.value());
}

/* 自定义 category 的 message() 抛出：error_code::message() 传播（message 无
 * noexcept 规范，[syserr.errcat.virtuals]）；覆盖返回行的异常清理路径。 */
namespace
{
class ThrowingMessageCategory : public cxx14::error_category
{
 public:
	virtual const char *name() const throw() { return "throwing-message"; }
	virtual cxx14::string message(int) const { throw 9; }
};
} // namespace

TEST(ErrorSystemError, MessageProviderExceptionPropagates)
{
	ThrowingMessageCategory cat;
	cxx14::error_code ec(1, cat);
	bool caught = false;
	try { ec.message(); }
	catch (int v) { caught = (v == 9); }
	catch (...) { }
	EXPECT_TRUE(caught);

	cxx14::error_condition cond(1, cat);
	bool caught2 = false;
	try { cond.message(); }
	catch (int v) { caught2 = (v == 9); }
	catch (...) { }
	EXPECT_TRUE(caught2);
}

TEST(ErrorSystemError, MessageTextAndStreamOperator)
{
	EXPECT_FALSE(cxx14::generic_category().message(EINVAL).empty());
	EXPECT_FALSE(cxx14::system_category().message(ENOENT).empty());
	EXPECT_FALSE(cxx14::make_error_code(cxx14::errc::invalid_argument).message().empty());
	EXPECT_FALSE(cxx14::make_error_condition(cxx14::errc::invalid_argument).message().empty());

	cxx14::error_code generic_five(5, cxx14::generic_category());
	std::ostringstream os;
	os << generic_five;
	EXPECT_EQ(cxx14::string("generic:5"), cxx14::string(os.str()));

	cxx14::error_code system_five(5, cxx14::system_category());
	std::ostringstream os2;
	os2 << system_five;
	EXPECT_EQ(cxx14::string("system:5"), cxx14::string(os2.str()));
}

TEST(ErrorSystemError, SafeBoolBoundaries)
{
	cxx14::error_code zero;
	cxx14::error_code nonzero(1, cxx14::generic_category());
	EXPECT_FALSE(zero);
	EXPECT_TRUE(!zero);
	EXPECT_TRUE(nonzero);
	EXPECT_FALSE(!nonzero);
	zero._Bool_dummy();                /* 安全 bool 桩（公开成员；B 类边界） */
	nonzero._Bool_dummy();

	cxx14::error_condition czero;
	cxx14::error_condition cnonzero(1, cxx14::system_category());
	EXPECT_FALSE(czero);
	EXPECT_TRUE(!czero);
	EXPECT_TRUE(cnonzero);
	EXPECT_FALSE(!cnonzero);
	czero._Bool_dummy();
	cnonzero._Bool_dummy();
}

TEST(ErrorSystemError, SystemErrorConstructors)
{
	cxx14::error_code ec(EINVAL, cxx14::generic_category());
	cxx14::string msg = ec.message();

	cxx14::system_error se0;                        /* 默认：error_code() */
	EXPECT_EQ(0, se0.code().value());
	EXPECT_TRUE(se0.code().category() == cxx14::system_category());
	EXPECT_TRUE(cxx14::string(se0.what()) == se0.code().message());

	cxx14::system_error se1(ec);
	EXPECT_EQ(EINVAL, se1.code().value());
	EXPECT_TRUE(se1.code().category() == cxx14::generic_category());
	EXPECT_TRUE(cxx14::string(se1.what()) == msg);

	cxx14::system_error se2(ec, "ctx");
	EXPECT_TRUE(cxx14::string(se2.what()) == cxx14::string("ctx: ") + msg);

	cxx14::system_error se3(ec, cxx14::string("ctxstr"));
	EXPECT_TRUE(cxx14::string(se3.what()) == cxx14::string("ctxstr: ") + msg);

	cxx14::system_error se4(EINVAL, cxx14::generic_category());
	EXPECT_EQ(EINVAL, se4.code().value());
	EXPECT_TRUE(cxx14::string(se4.what()) == msg);

	cxx14::system_error se5(EINVAL, cxx14::generic_category(), "ctx");
	EXPECT_TRUE(cxx14::string(se5.what()) == cxx14::string("ctx: ") + msg);

	cxx14::system_error se6(EINVAL, cxx14::generic_category(), cxx14::string("ctxstr"));
	EXPECT_TRUE(cxx14::string(se6.what()) == cxx14::string("ctxstr: ") + msg);

	/* virtual 析构：经 std::runtime_error* 删除。 */
	std::runtime_error *heap = new cxx14::system_error(ec);
	EXPECT_EQ(EINVAL, (static_cast<cxx14::system_error *>(heap))->code().value());
	delete heap;
}

TEST(ErrorSystemError, ThrowHelpers)
{
	bool caught_system_error = false;
	try { cxx14::__throw_system_error(EINVAL); }
	catch (const cxx14::system_error &e)
	{
		caught_system_error = true;
		EXPECT_EQ(EINVAL, e.code().value());
		EXPECT_TRUE(e.code().category() == cxx14::system_category());
	}
	EXPECT_TRUE(caught_system_error);

	bool caught_runtime = false;
	try { cxx14::detail::error::__throw_runtime_error("rt"); }
	catch (const std::runtime_error &e)
	{ caught_runtime = cxx14::string(e.what()) == "rt"; }
	EXPECT_TRUE(caught_runtime);

	bool caught_invalid = false;
	try { cxx14::detail::error::__throw_invalid_argument("ia"); }
	catch (const std::invalid_argument &e)
	{ caught_invalid = cxx14::string(e.what()) == "ia"; }
	EXPECT_TRUE(caught_invalid);

	bool caught_out_of_range = false;
	try { cxx14::detail::error::__throw_out_of_range("oor"); }
	catch (const std::out_of_range &e)
	{ caught_out_of_range = cxx14::string(e.what()) == "oor"; }
	EXPECT_TRUE(caught_out_of_range);

	bool caught_logic = false;
	try { cxx14::detail::error::__throw_logic_error("le"); }
	catch (const std::logic_error &e)
	{ caught_logic = cxx14::string(e.what()) == "le"; }
	EXPECT_TRUE(caught_logic);
}

TEST(ErrorSystemError, ComparisonBranchCoverage)
{
	/* operator<(error_code)：category< 真 / category 相等 value< 真 / value< 假 / category 不等 */
	cxx14::error_code g4(4, cxx14::generic_category());
	cxx14::error_code g5(5, cxx14::generic_category());
	EXPECT_TRUE(g4 < g5);
	EXPECT_FALSE(g5 < g4);
	EXPECT_FALSE(g5 < g5);
	cxx14::error_code s5(5, cxx14::system_category());
	EXPECT_TRUE((g5 < s5) != (s5 < g5));

	/* operator==(error_code,error_code) */
	EXPECT_TRUE(g5 == cxx14::error_code(5, cxx14::generic_category()));
	EXPECT_FALSE(g5 == cxx14::error_code(6, cxx14::generic_category()));
	EXPECT_FALSE(g5 == s5);
	EXPECT_TRUE(g5 != s5);

	/* operator<(error_condition) */
	cxx14::error_condition c4(4, cxx14::generic_category());
	cxx14::error_condition c5(5, cxx14::generic_category());
	EXPECT_TRUE(c4 < c5);
	EXPECT_FALSE(c5 < c4);
	EXPECT_FALSE(c5 < c5);
	cxx14::error_condition sc5(5, cxx14::system_category());
	EXPECT_TRUE((c5 < sc5) != (sc5 < c5));

	/* operator==(error_condition,error_condition) */
	EXPECT_TRUE(c5 == cxx14::error_condition(5, cxx14::generic_category()));
	EXPECT_FALSE(c5 == cxx14::error_condition(6, cxx14::generic_category()));
	EXPECT_FALSE(c5 == sc5);
	EXPECT_TRUE(c5 != sc5);

	/* operator==(error_code,error_condition)：第一操作数真 / 第二操作数真 / 全假 */
	EXPECT_TRUE(g5 == cxx14::error_condition(5, cxx14::generic_category()));
	EXPECT_TRUE(cxx14::error_code(EINVAL, cxx14::system_category())
	            == cxx14::make_error_condition(cxx14::errc::invalid_argument));
	EXPECT_TRUE(cxx14::error_code(5, cxx14::system_category())
	            == cxx14::error_condition(5, cxx14::system_category()));
	EXPECT_FALSE(cxx14::error_code(5, cxx14::system_category())
	             == cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory));
	EXPECT_TRUE(cxx14::error_code(5, cxx14::generic_category())
	            != cxx14::error_condition(6, cxx14::generic_category()));

	/* operator==(error_condition,error_code) 的对称分支 */
	EXPECT_TRUE(cxx14::error_condition(5, cxx14::generic_category())
	            == cxx14::error_code(5, cxx14::generic_category()));
	EXPECT_TRUE(cxx14::make_error_condition(cxx14::errc::invalid_argument)
	            == cxx14::error_code(EINVAL, cxx14::system_category()));
	EXPECT_FALSE(cxx14::error_condition(5, cxx14::generic_category())
	             == cxx14::error_code(6, cxx14::generic_category()));
}

/* BUG-ERROR-009 回归（2026-12-07 已修复转绿）：历史上
 * _System_error_category::equivalent(const error_code&, int) 多了一个
 * `default_error_condition(i) == code` 操作数，使 generic_category 的 code
 * 被 system_category 误判等价；C++14 std 语义 = *this == code.category()
 * && code.value() == i（GCC 6.4 参考源 system_error.cc 也只有基类实现）。
 * 本用例保留为回归保护：任何人重新引入该操作数会立即失败。 */
TEST(ErrorSystemError, KnownBugSystemCategoryEquivalentCode)
{
	const cxx14::error_code generic_enoent(ENOENT, cxx14::generic_category());
	EXPECT_FALSE(cxx14::system_category().equivalent(generic_enoent, ENOENT))
		<< "BUG-ERROR-009: system_category().equivalent(generic code, i) 应为 false";
	EXPECT_FALSE(generic_enoent
	             == cxx14::error_condition(ENOENT, cxx14::system_category()))
		<< "BUG-ERROR-009: error_code(generic) == error_condition(system) 应为 false";
	EXPECT_TRUE(generic_enoent
	            == cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory))
		<< "对照：generic code 与 generic condition 等价应为 true";
}

#if defined(_MSC_VER)
/* MSVC 平台实现定义边界（契约 §7.6/§7.4，Windows 显式断言）：
 * cxx14 的 message() 固定委托宿主 strerror（≠ std::system_category().message()
 * 的 FormatMessage Win32 文本）；default_error_condition 固定按 GCC 6.4 语义
 * 返回同值 generic 条件（MSVC std 会把 errno 重映射成 errc 值，如 EPERM→40）。
 * 本库承诺的是稳定语义，不是“与宿主 std 逐值一致”。 */
TEST(ErrorSystemError, MSVCPlatformDefinedBoundaries)
{
	EXPECT_EQ(cxx14::string(::strerror(ENOENT)),
	          cxx14::system_category().message(ENOENT));
	EXPECT_EQ(cxx14::string("generic"),
	          cxx14::system_category().default_error_condition(ENOENT)
	              .category().name());
	EXPECT_EQ(ENOENT,
	          cxx14::system_category().default_error_condition(ENOENT).value());
	EXPECT_TRUE(cxx14::system_category().equivalent(
	    cxx14::error_code(ENOENT, cxx14::system_category()), ENOENT));
}
#endif

/* 双标准差分：<system_error> 契约（C++98 cxx14 vs C++14 std）逐项一致。 */
TEST(ErrorSystemError, MatchesStdOracle)
{
	const int std_count = err_se_std_count();
	ASSERT_GT(std_count, 0);
	ASSERT_EQ((int)(sizeof(err_se_local_cases) / sizeof(err_se_local_cases[0])),
	          std_count);
	const ERR_SE_CASE *std_cases = err_se_std_cases();
	/* 参考侧宿主能力（task-137）：旧 libstdc++（5.4 实测）未实现 system_category()
	 * 的 POSIX errno → generic 映射（C++14 [syserr] 要求）。这类“旧宿主参考侧
	 * 语义差异”按 D 类平台边界处理：参考侧放宽（跳过等值比对），C++98 侧仍断言
	 * 标准语义（cxx14=1）。现代宿主上参考侧值=1，等值比对照常严格。 */
	const int std_posix_system_mapping = err_se_std_has_posix_system_mapping();
	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(err_se_local_cases[i].name, std_cases[i].name) << "case #" << i;
		if (!std_posix_system_mapping
		    && err_se_local_cases[i].value == 1 && std_cases[i].value == 0
		    && (std::strcmp(err_se_local_cases[i].name,
		                    "system_default_condition_generic") == 0
		        || std::strcmp(err_se_local_cases[i].name,
		                       "code_eq_cond_system_errno") == 0
		        || std::strcmp(err_se_local_cases[i].name,
		                       "cond_eq_code_system_errno") == 0
		        || std::strcmp(err_se_local_cases[i].name,
		                       "system_equivalent_cond") == 0))
		{
			/* 旧宿主参考侧无 POSIX 映射 → std=0；C++98 侧按标准实现 = 1。
			 * 仅这 4 个已登记行放宽（参考侧语义差异），其余行仍严格等值。 */
			continue;
		}
		EXPECT_EQ(err_se_local_cases[i].value, std_cases[i].value)
			<< err_se_local_cases[i].name;
	}
}

/* -O0 覆盖率重基线（task-139）暴露的 BUG-ERROR-009 修复缺口：
 * `_System_error_category::equivalent(const error_code&, int)` 的
 * `*this == __code.category() && __code.value() == __i` 中，**category 相同、
 * value 不同** 时第二个操作数 false 方向从未被测（-O3 时该臂因行号偏移
 * 被误当作 cleanup landing-pad 登记为不可达；-O0 下归属回真实条件分支）。
 * C++14 [syserr.errcat.virtuals]/7 默认行为：类别相同且值相等才等价。 */
TEST(ErrorSystemError, SystemCategoryEquivalentCodeValueMismatch)
{
	const cxx14::error_code system_enoent(ENOENT, cxx14::system_category());
	EXPECT_FALSE(cxx14::system_category().equivalent(system_enoent, EACCES))
		<< "同 category 不同 value 应不等价（第二个 && 操作数 false 方向）";
	/* 对照：同 category 同 value 仍为 true */
	EXPECT_TRUE(cxx14::system_category().equivalent(system_enoent, ENOENT));
}
