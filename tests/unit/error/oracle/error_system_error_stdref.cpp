/* error 模块 oracle 参考侧（C++14 / std::）：<system_error> 契约。
 * 只 include 标准库头与该目录内用例表（禁止 include <cxx14/...>）。 */
#include <cerrno>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>

#include "error_system_error_cases.hpp"

/* libc++ 把 no_message_available/no_stream_resources/not_a_stream/stream_timeout
 * 等旧 POSIX 名 errc 枚举标为 deprecated（取值不变）；参考侧只是取整数值做对拍，
 * 不是测试 POSIX 名可用性，故就地屏蔽该告警。 */
#if defined(__clang__)
# pragma clang diagnostic push
# pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif

namespace
{

int std_code_stream_matches()
{
	std::ostringstream os;
	os << std::error_code(5, std::generic_category());
	return os.str() == "generic:5" ? 1 : 0;
}

int std_system_error_what_is_message()
{
	std::error_code ec(EINVAL, std::generic_category());
	std::system_error se(ec);
	return std::strcmp(se.what(), ec.message().c_str()) == 0 ? 1 : 0;
}

int std_system_error_what_prefix()
{
	std::error_code ec(EINVAL, std::generic_category());
	std::system_error se(ec, "ctx");
	return std::string(se.what()) == (std::string("ctx: ") + ec.message()) ? 1 : 0;
}

int std_system_error_int_ctor_what()
{
	std::system_error se(EINVAL, std::generic_category(), "ctx");
	std::error_code ec = se.code();
	return (ec.value() == EINVAL) && (ec.category() == std::generic_category())
	       && (std::string(se.what()) == (std::string("ctx: ") + ec.message())) ? 1 : 0;
}

int std_system_error_caught_as_runtime_error()
{
	std::error_code ec(EINVAL, std::generic_category());
	try { throw std::system_error(ec); }
	catch (const std::runtime_error &) { return 1; }
	catch (...) { return 0; }
}

} // namespace

#define ERR_CASE(name, expr) { #name, (int)(expr) },
static const ERR_SE_CASE err_se_cases[] = {
	ERR_CASE(errc_address_family_not_supported, ((int)std::errc::address_family_not_supported) == ((int)EAFNOSUPPORT))
	ERR_CASE(errc_address_in_use, ((int)std::errc::address_in_use) == ((int)EADDRINUSE))
	ERR_CASE(errc_address_not_available, ((int)std::errc::address_not_available) == ((int)EADDRNOTAVAIL))
	ERR_CASE(errc_already_connected, ((int)std::errc::already_connected) == ((int)EISCONN))
	ERR_CASE(errc_argument_list_too_long, ((int)std::errc::argument_list_too_long) == ((int)E2BIG))
	ERR_CASE(errc_argument_out_of_domain, ((int)std::errc::argument_out_of_domain) == ((int)EDOM))
	ERR_CASE(errc_bad_address, ((int)std::errc::bad_address) == ((int)EFAULT))
	ERR_CASE(errc_bad_file_descriptor, ((int)std::errc::bad_file_descriptor) == ((int)EBADF))
#ifdef EBADMSG
	ERR_CASE(errc_bad_message, ((int)std::errc::bad_message) == ((int)EBADMSG))
#endif
	ERR_CASE(errc_broken_pipe, ((int)std::errc::broken_pipe) == ((int)EPIPE))
	ERR_CASE(errc_connection_aborted, ((int)std::errc::connection_aborted) == ((int)ECONNABORTED))
	ERR_CASE(errc_connection_already_in_progress, ((int)std::errc::connection_already_in_progress) == ((int)EALREADY))
	ERR_CASE(errc_connection_refused, ((int)std::errc::connection_refused) == ((int)ECONNREFUSED))
	ERR_CASE(errc_connection_reset, ((int)std::errc::connection_reset) == ((int)ECONNRESET))
	ERR_CASE(errc_cross_device_link, ((int)std::errc::cross_device_link) == ((int)EXDEV))
	ERR_CASE(errc_destination_address_required, ((int)std::errc::destination_address_required) == ((int)EDESTADDRREQ))
	ERR_CASE(errc_device_or_resource_busy, ((int)std::errc::device_or_resource_busy) == ((int)EBUSY))
	ERR_CASE(errc_directory_not_empty, ((int)std::errc::directory_not_empty) == ((int)ENOTEMPTY))
	ERR_CASE(errc_executable_format_error, ((int)std::errc::executable_format_error) == ((int)ENOEXEC))
	ERR_CASE(errc_file_exists, ((int)std::errc::file_exists) == ((int)EEXIST))
	ERR_CASE(errc_file_too_large, ((int)std::errc::file_too_large) == ((int)EFBIG))
	ERR_CASE(errc_filename_too_long, ((int)std::errc::filename_too_long) == ((int)ENAMETOOLONG))
	ERR_CASE(errc_function_not_supported, ((int)std::errc::function_not_supported) == ((int)ENOSYS))
	ERR_CASE(errc_host_unreachable, ((int)std::errc::host_unreachable) == ((int)EHOSTUNREACH))
#ifdef EIDRM
	ERR_CASE(errc_identifier_removed, ((int)std::errc::identifier_removed) == ((int)EIDRM))
#endif
	ERR_CASE(errc_illegal_byte_sequence, ((int)std::errc::illegal_byte_sequence) == ((int)EILSEQ))
	ERR_CASE(errc_inappropriate_io_control_operation, ((int)std::errc::inappropriate_io_control_operation) == ((int)ENOTTY))
	ERR_CASE(errc_interrupted, ((int)std::errc::interrupted) == ((int)EINTR))
	ERR_CASE(errc_invalid_argument, ((int)std::errc::invalid_argument) == ((int)EINVAL))
	ERR_CASE(errc_invalid_seek, ((int)std::errc::invalid_seek) == ((int)ESPIPE))
	ERR_CASE(errc_io_error, ((int)std::errc::io_error) == ((int)EIO))
	ERR_CASE(errc_is_a_directory, ((int)std::errc::is_a_directory) == ((int)EISDIR))
	ERR_CASE(errc_message_size, ((int)std::errc::message_size) == ((int)EMSGSIZE))
	ERR_CASE(errc_network_down, ((int)std::errc::network_down) == ((int)ENETDOWN))
	ERR_CASE(errc_network_reset, ((int)std::errc::network_reset) == ((int)ENETRESET))
	ERR_CASE(errc_network_unreachable, ((int)std::errc::network_unreachable) == ((int)ENETUNREACH))
	ERR_CASE(errc_no_buffer_space, ((int)std::errc::no_buffer_space) == ((int)ENOBUFS))
	ERR_CASE(errc_no_child_process, ((int)std::errc::no_child_process) == ((int)ECHILD))
#ifdef ENOLINK
	ERR_CASE(errc_no_link, ((int)std::errc::no_link) == ((int)ENOLINK))
#endif
	ERR_CASE(errc_no_lock_available, ((int)std::errc::no_lock_available) == ((int)ENOLCK))
#ifdef ENODATA
	ERR_CASE(errc_no_message_available, ((int)std::errc::no_message_available) == ((int)ENODATA))
#endif
	ERR_CASE(errc_no_message, ((int)std::errc::no_message) == ((int)ENOMSG))
	ERR_CASE(errc_no_protocol_option, ((int)std::errc::no_protocol_option) == ((int)ENOPROTOOPT))
	ERR_CASE(errc_no_space_on_device, ((int)std::errc::no_space_on_device) == ((int)ENOSPC))
#ifdef ENOSR
	ERR_CASE(errc_no_stream_resources, ((int)std::errc::no_stream_resources) == ((int)ENOSR))
#endif
	ERR_CASE(errc_no_such_device_or_address, ((int)std::errc::no_such_device_or_address) == ((int)ENXIO))
	ERR_CASE(errc_no_such_device, ((int)std::errc::no_such_device) == ((int)ENODEV))
	ERR_CASE(errc_no_such_file_or_directory, ((int)std::errc::no_such_file_or_directory) == ((int)ENOENT))
	ERR_CASE(errc_no_such_process, ((int)std::errc::no_such_process) == ((int)ESRCH))
	ERR_CASE(errc_not_a_directory, ((int)std::errc::not_a_directory) == ((int)ENOTDIR))
	ERR_CASE(errc_not_a_socket, ((int)std::errc::not_a_socket) == ((int)ENOTSOCK))
#ifdef ENOSTR
	ERR_CASE(errc_not_a_stream, ((int)std::errc::not_a_stream) == ((int)ENOSTR))
#endif
	ERR_CASE(errc_not_connected, ((int)std::errc::not_connected) == ((int)ENOTCONN))
	ERR_CASE(errc_not_enough_memory, ((int)std::errc::not_enough_memory) == ((int)ENOMEM))
#ifdef ENOTSUP
	ERR_CASE(errc_not_supported, ((int)std::errc::not_supported) == ((int)ENOTSUP))
#endif
#ifdef ECANCELED
	ERR_CASE(errc_operation_canceled, ((int)std::errc::operation_canceled) == ((int)ECANCELED))
#endif
	ERR_CASE(errc_operation_in_progress, ((int)std::errc::operation_in_progress) == ((int)EINPROGRESS))
	ERR_CASE(errc_operation_not_permitted, ((int)std::errc::operation_not_permitted) == ((int)EPERM))
	ERR_CASE(errc_operation_not_supported, ((int)std::errc::operation_not_supported) == ((int)EOPNOTSUPP))
	ERR_CASE(errc_operation_would_block, ((int)std::errc::operation_would_block) == ((int)EWOULDBLOCK))
#ifdef EOWNERDEAD
	ERR_CASE(errc_owner_dead, ((int)std::errc::owner_dead) == ((int)EOWNERDEAD))
#endif
	ERR_CASE(errc_permission_denied, ((int)std::errc::permission_denied) == ((int)EACCES))
#ifdef EPROTO
	ERR_CASE(errc_protocol_error, ((int)std::errc::protocol_error) == ((int)EPROTO))
#endif
	ERR_CASE(errc_protocol_not_supported, ((int)std::errc::protocol_not_supported) == ((int)EPROTONOSUPPORT))
	ERR_CASE(errc_read_only_file_system, ((int)std::errc::read_only_file_system) == ((int)EROFS))
	ERR_CASE(errc_resource_deadlock_would_occur, ((int)std::errc::resource_deadlock_would_occur) == ((int)EDEADLK))
	ERR_CASE(errc_resource_unavailable_try_again, ((int)std::errc::resource_unavailable_try_again) == ((int)EAGAIN))
	ERR_CASE(errc_result_out_of_range, ((int)std::errc::result_out_of_range) == ((int)ERANGE))
#ifdef ENOTRECOVERABLE
	ERR_CASE(errc_state_not_recoverable, ((int)std::errc::state_not_recoverable) == ((int)ENOTRECOVERABLE))
#endif
#ifdef ETIME
	ERR_CASE(errc_stream_timeout, ((int)std::errc::stream_timeout) == ((int)ETIME))
#endif
#ifdef ETXTBSY
	ERR_CASE(errc_text_file_busy, ((int)std::errc::text_file_busy) == ((int)ETXTBSY))
#endif
	ERR_CASE(errc_timed_out, ((int)std::errc::timed_out) == ((int)ETIMEDOUT))
	ERR_CASE(errc_too_many_files_open_in_system, ((int)std::errc::too_many_files_open_in_system) == ((int)ENFILE))
	ERR_CASE(errc_too_many_files_open, ((int)std::errc::too_many_files_open) == ((int)EMFILE))
	ERR_CASE(errc_too_many_links, ((int)std::errc::too_many_links) == ((int)EMLINK))
	ERR_CASE(errc_too_many_symbolic_link_levels, ((int)std::errc::too_many_symbolic_link_levels) == ((int)ELOOP))
#ifdef EOVERFLOW
	ERR_CASE(errc_value_too_large, ((int)std::errc::value_too_large) == ((int)EOVERFLOW))
#endif
	ERR_CASE(errc_wrong_protocol_type, ((int)std::errc::wrong_protocol_type) == ((int)EPROTOTYPE))
	ERR_CASE(cat_generic_name, std::strcmp(std::generic_category().name(), "generic") == 0)
	ERR_CASE(cat_system_name, std::strcmp(std::system_category().name(), "system") == 0)
	ERR_CASE(cat_generic_same_object, &std::generic_category() == &std::generic_category())
	ERR_CASE(cat_system_same_object, &std::system_category() == &std::system_category())
	ERR_CASE(cat_generic_ne_system, std::generic_category() != std::system_category())
	ERR_CASE(cat_generic_eq_self, std::generic_category() == std::generic_category())
	ERR_CASE(cat_order_total, (std::generic_category() < std::system_category())
	                          || (std::system_category() < std::generic_category()))
	ERR_CASE(code_default_value, std::error_code().value())
	ERR_CASE(code_default_category_system, std::error_code().category() == std::system_category())
	ERR_CASE(code_default_bool_false, std::error_code() ? 0 : 1)
	ERR_CASE(code_clear, []() -> int { std::error_code ec(5, std::generic_category()); ec.clear();
	                                   return ec.value() == 0 && ec.category() == std::system_category(); }())
	ERR_CASE(code_assign, []() -> int { std::error_code ec; ec.assign(7, std::system_category());
	                                    return ec.value() == 7 && ec.category() == std::system_category(); }())
	ERR_CASE(code_message_nonempty, std::error_code(ENOENT, std::generic_category()).message().size() > 0)
	ERR_CASE(code_message_system_nonempty, std::error_code(ENOENT, std::system_category()).message().size() > 0)
	ERR_CASE(code_message_unknown_nonempty, std::error_code(99999, std::generic_category()).message().size() > 0)
	ERR_CASE(cond_default_value, std::error_condition().value())
	ERR_CASE(cond_default_category_generic, std::error_condition().category() == std::generic_category())
	ERR_CASE(cond_default_bool_false, std::error_condition() ? 0 : 1)
	ERR_CASE(cond_clear, []() -> int { std::error_condition ec(5, std::system_category()); ec.clear();
	                                   return ec.value() == 0 && ec.category() == std::generic_category(); }())
	ERR_CASE(cond_assign, []() -> int { std::error_condition ec; ec.assign(7, std::system_category());
	                                    return ec.value() == 7 && ec.category() == std::system_category(); }())
	ERR_CASE(make_code_errc_einval, std::make_error_code(std::errc::invalid_argument).value() == EINVAL)
	ERR_CASE(make_code_errc_generic, std::make_error_code(std::errc::invalid_argument).category() == std::generic_category())
	ERR_CASE(make_code_errc_bool_true, std::make_error_code(std::errc::invalid_argument) ? 1 : 0)
	ERR_CASE(make_cond_errc_einval, std::make_error_condition(std::errc::invalid_argument).value() == EINVAL)
	ERR_CASE(make_cond_errc_generic, std::make_error_condition(std::errc::invalid_argument).category() == std::generic_category())
	ERR_CASE(make_cond_errc_bool_true, std::make_error_condition(std::errc::invalid_argument) ? 1 : 0)
	ERR_CASE(code_default_condition_generic, []() -> int {
		std::error_code ec(EINVAL, std::generic_category());
		std::error_condition c = ec.default_error_condition();
		return c.value() == EINVAL && c.category() == std::generic_category(); }())
	ERR_CASE(system_default_condition_generic, []() -> int {
		std::error_condition c = std::system_category().default_error_condition(ENOENT);
		return c.value() == ENOENT && c.category() == std::generic_category(); }())
	ERR_CASE(code_eq_code_same, std::error_code(5, std::generic_category()) == std::error_code(5, std::generic_category()))
	ERR_CASE(code_eq_code_diff_value, std::error_code(5, std::generic_category()) != std::error_code(6, std::generic_category()))
	ERR_CASE(code_lt_same_category, std::error_code(4, std::generic_category()) < std::error_code(5, std::generic_category()))
	ERR_CASE(code_lt_equal_false, std::error_code(5, std::generic_category()) < std::error_code(5, std::generic_category()) ? 0 : 1)
	ERR_CASE(code_order_diff_categories_total, []() -> int {
		std::error_code a(5, std::generic_category());
		std::error_code b(5, std::system_category());
		return ((a < b) != (b < a)) ? 1 : 0; }())
	ERR_CASE(cond_eq_cond_same, std::error_condition(5, std::generic_category()) == std::error_condition(5, std::generic_category()))
	ERR_CASE(cond_ne_cond_diff, std::error_condition(5, std::generic_category()) != std::error_condition(6, std::generic_category()))
	ERR_CASE(cond_lt_same_category, std::error_condition(4, std::generic_category()) < std::error_condition(5, std::generic_category()))
	ERR_CASE(code_eq_cond_system_errno, std::error_code(ENOENT, std::system_category())
	                                     == std::make_error_condition(std::errc::no_such_file_or_directory))
	ERR_CASE(cond_eq_code_system_errno, std::make_error_condition(std::errc::no_such_file_or_directory)
	                                     == std::error_code(ENOENT, std::system_category()))
	ERR_CASE(code_eq_cond_same_category, std::error_code(5, std::generic_category())
	                                      == std::error_condition(5, std::generic_category()))
	ERR_CASE(code_ne_cond_diff_value, std::error_code(5, std::generic_category())
	                                   != std::error_condition(6, std::generic_category()))
	ERR_CASE(code_system_eq_cond_system, std::error_code(5, std::system_category())
	                                      == std::error_condition(5, std::system_category()))
	ERR_CASE(system_equivalent_cond, std::system_category().equivalent(
		ENOENT, std::make_error_condition(std::errc::no_such_file_or_directory)))
	ERR_CASE(system_equivalent_code, std::system_category().equivalent(
		std::error_code(ENOENT, std::system_category()), ENOENT))
	ERR_CASE(generic_equivalent_cond, std::generic_category().equivalent(
		ENOENT, std::make_error_condition(std::errc::no_such_file_or_directory)))
	ERR_CASE(generic_equivalent_code, std::generic_category().equivalent(
		std::error_code(ENOENT, std::generic_category()), ENOENT))
	ERR_CASE(generic_not_equivalent_code_wrong_category, std::generic_category().equivalent(
		std::error_code(ENOENT, std::system_category()), ENOENT) ? 0 : 1)
	ERR_CASE(code_stream_matches, std_code_stream_matches())
	ERR_CASE(system_error_what_is_message, std_system_error_what_is_message())
	ERR_CASE(system_error_what_prefix, std_system_error_what_prefix())
	ERR_CASE(system_error_int_ctor_what, std_system_error_int_ctor_what())
	ERR_CASE(system_error_caught_as_runtime_error, std_system_error_caught_as_runtime_error())
	ERR_CASE(system_error_code_accessor, []() -> int {
		std::error_code ec(EINVAL, std::generic_category());
		std::system_error se(ec);
		return se.code() == ec ? 1 : 0; }())
	ERR_CASE(is_error_code_enum_int_false, std::is_error_code_enum<int>::value ? 0 : 1)
	ERR_CASE(is_error_condition_enum_int_false, std::is_error_condition_enum<int>::value ? 0 : 1)
	ERR_CASE(is_error_condition_enum_errc_true, std::is_error_condition_enum<std::errc>::value ? 1 : 0)
	ERR_CASE(is_error_code_enum_errc_false, std::is_error_code_enum<std::errc>::value ? 0 : 1)
};
#undef ERR_CASE

/* 参考侧宿主能力探针（task-137）：见 error_system_error_cases.hpp 声明。
 * 标准要求 system_category().default_error_condition(ENOENT) 映射到 generic
 * 类别（POSIX 规定），且 system code 与 generic condition 等价。libstdc++ 5.4
 * 未实现该映射（旧宿主参考侧事实），现代 libstdc++/libc++ 已实现。 */
extern "C" int err_se_std_has_posix_system_mapping(void)
{
	std::error_condition c = std::system_category().default_error_condition(ENOENT);
	return (c.value() == ENOENT && c.category() == std::generic_category()
	        && std::system_category().equivalent(
	               ENOENT, std::make_error_condition(std::errc::no_such_file_or_directory)))
	           ? 1
	           : 0;
}

extern "C" const ERR_SE_CASE *err_se_std_cases(void)
{
	return err_se_cases;
}

extern "C" int err_se_std_count(void)
{
	return (int)(sizeof(err_se_cases) / sizeof(err_se_cases[0]));
}

#if defined(__clang__)
# pragma clang diagnostic pop
#endif
