// -*- C++ -*-
// ===========================================================================
// hunt_errno_matrix.cpp —— 6 平台 errno/消息矩阵探针（可移植，C++11/0x）。
//
// 输出每行一条确定性记录，跨平台 diff 得到 errno 映射/文本差异矩阵：
//   ENV <os> <compiler>
//   CODE <n> GENERIC="<cxx14 generic msg>" STDGENERIC="<std generic msg>"
//          SYSTEM="<cxx14 system msg>" STDSYSTEM="<std system msg>"
//          DEVCAT=<cxx14 system default_error_condition category name>
//          STDDEVCAT=<std ...> DEVVAL=<value> STDDEVVAL=<value>
//          EQCODE=<cxx14 system.equivalent(code(system,n),n)>
//          EQGEN=<cxx14 system.equivalent(n, condition(generic,n))>
//          EQSYS=<cxx14 system.equivalent(n, condition(system,n))>
//          OP1=<cxx14 code(system,n)==condition(generic,n)>
//          OP1STD=<std ...> MESSAGEEQ=<cxx14 system msg == std system msg>
// ===========================================================================
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>

#include <cxx14/error/error.hpp>

#if defined(_MSVC_LANG)
# define HUNT_CPLUSPLUS _MSVC_LANG
#else
# define HUNT_CPLUSPLUS __cplusplus
#endif

#if HUNT_CPLUSPLUS >= 201103L
# include <system_error>
# define HUNT_HAS_STD 1
#else
# define HUNT_HAS_STD 0
#endif

static std::string
esc(const std::string& s)
{
	std::string out;
	for (std::size_t i = 0; i < s.size(); ++i)
	{
		const char c = s[i];
		if (c == '"' || c == '\\')
		{
			out += '\\';
			out += c;
		}
		else if (static_cast<unsigned char>(c) < 0x20)
		{
			char buf[8];
			std::snprintf(buf, sizeof(buf), "\\x%02x",
			              static_cast<unsigned>(static_cast<unsigned char>(c)));
			out += buf;
		}
		else
			out += c;
	}
	return out;
}

static const char*
os_name()
{
#if defined(_WIN32)
	return "windows";
#elif defined(__APPLE__)
	return "macos";
#elif defined(__linux__)
	return "linux";
#else
	return "unknown";
#endif
}

static const char*
compiler_name()
{
#if defined(_MSC_VER)
	return "msvc";
#elif defined(__clang__)
	return "clang";
#elif defined(__GNUC__)
	return "gcc";
#else
	return "unknown";
#endif
}

static void
dump_code(int n)
{
	const std::string cg = cxx14::generic_category().message(n);
#if HUNT_HAS_STD
	const std::string sg = std::generic_category().message(n);
#else
	const std::string sg = "";
#endif
	const std::string cs = cxx14::system_category().message(n);
#if HUNT_HAS_STD
	const std::string ss = std::system_category().message(n);
	const std::error_condition sdev =
		std::system_category().default_error_condition(n);
	const bool op1_std =
		std::error_code(n, std::system_category())
		== std::error_condition(n, std::generic_category());
	const bool eqgen_std =
		std::system_category().equivalent(
			n, std::error_condition(n, std::generic_category()));
	const bool eqsys_std =
		std::system_category().equivalent(
			n, std::error_condition(n, std::system_category()));
	const bool eqcode_std =
		std::system_category().equivalent(
			std::error_code(n, std::system_category()), n);
#else
# error "hunt_errno_matrix 需要 C++11/0x 的 std::error_code 作参考侧"
#endif

	const cxx14::error_condition cdev =
		cxx14::system_category().default_error_condition(n);
	const bool op1 =
		cxx14::error_code(n, cxx14::system_category())
		== cxx14::error_condition(n, cxx14::generic_category());
	const bool eqgen =
		cxx14::system_category().equivalent(
			n, cxx14::error_condition(n, cxx14::generic_category()));
	const bool eqsys =
		cxx14::system_category().equivalent(
			n, cxx14::error_condition(n, cxx14::system_category()));
	const bool eqcode =
		cxx14::system_category().equivalent(
			cxx14::error_code(n, cxx14::system_category()), n);

	std::printf(
		"CODE %d GENERIC=\"%s\" STDGENERIC=\"%s\" SYSTEM=\"%s\" "
		"STDSYSTEM=\"%s\" DEVCAT=%s STDDEVCAT=%s DEVVAL=%d STDDEVVAL=%d "
		"EQCODE=%d EQCODE_STD=%d EQGEN=%d EQGEN_STD=%d EQSYS=%d EQSYS_STD=%d "
		"OP1=%d OP1_STD=%d MESSAGEEQ=%d\n",
		n, esc(cg).c_str(), esc(sg).c_str(), esc(cs).c_str(), esc(ss).c_str(),
		cdev.category().name(), HUNT_HAS_STD ? sdev.category().name() : "-",
		cdev.value(), HUNT_HAS_STD ? sdev.value() : 0,
		(int)eqcode, (int)eqcode_std, (int)eqgen, (int)eqgen_std,
		(int)eqsys, (int)eqsys_std, (int)op1, (int)op1_std,
		cs == ss);
}

int
main()
{
	std::printf("ENV os=%s compiler=%s cplusplus=%ld\n", os_name(),
	            compiler_name(), (long)HUNT_CPLUSPLUS);

	/* 全部 errc 常量值 + 常见/越界 errno 值。 */
	static const int codes[] = {
		0, 1, 2, ENOENT, EINVAL, EACCES, EAGAIN, EWOULDBLOCK, ENOMEM,
		ENOSPC, EIO, EISDIR, ENOTDIR, EEXIST, EBADF, EFAULT, EBUSY,
		EDOM, ERANGE, EPIPE, ESPIPE, EPROTO, ENOSYS, ENOTSUP, ETIMEDOUT,
		ECONNREFUSED, ECONNRESET, EHOSTUNREACH, ENETUNREACH, EAFNOSUPPORT,
		5, 42, 106, 107, 1000, 65535, -1
	};
	const int n = (int)(sizeof(codes) / sizeof(codes[0]));
	for (int i = 0; i < n; ++i)
		dump_code(codes[i]);

	/* errc → 条件 value 一致性（cxx14 与 errno/宿主 std 三方）。 */
#define HUNT_ERRC_ROW(name) \
	do { \
		std::printf("ERRC %s value=%d\n", #name, \
		            (int)cxx14::errc::name); \
	} while (0)
	HUNT_ERRC_ROW(address_family_not_supported);
	HUNT_ERRC_ROW(address_in_use);
	HUNT_ERRC_ROW(address_not_available);
	HUNT_ERRC_ROW(already_connected);
	HUNT_ERRC_ROW(argument_list_too_long);
	HUNT_ERRC_ROW(argument_out_of_domain);
	HUNT_ERRC_ROW(bad_address);
	HUNT_ERRC_ROW(bad_file_descriptor);
	HUNT_ERRC_ROW(broken_pipe);
	HUNT_ERRC_ROW(connection_aborted);
	HUNT_ERRC_ROW(connection_already_in_progress);
	HUNT_ERRC_ROW(connection_refused);
	HUNT_ERRC_ROW(connection_reset);
	HUNT_ERRC_ROW(cross_device_link);
	HUNT_ERRC_ROW(destination_address_required);
	HUNT_ERRC_ROW(device_or_resource_busy);
	HUNT_ERRC_ROW(directory_not_empty);
	HUNT_ERRC_ROW(executable_format_error);
	HUNT_ERRC_ROW(file_exists);
	HUNT_ERRC_ROW(file_too_large);
	HUNT_ERRC_ROW(filename_too_long);
	HUNT_ERRC_ROW(function_not_supported);
	HUNT_ERRC_ROW(host_unreachable);
	HUNT_ERRC_ROW(illegal_byte_sequence);
	HUNT_ERRC_ROW(inappropriate_io_control_operation);
	HUNT_ERRC_ROW(interrupted);
	HUNT_ERRC_ROW(invalid_argument);
	HUNT_ERRC_ROW(invalid_seek);
	HUNT_ERRC_ROW(io_error);
	HUNT_ERRC_ROW(is_a_directory);
	HUNT_ERRC_ROW(message_size);
	HUNT_ERRC_ROW(network_down);
	HUNT_ERRC_ROW(network_reset);
	HUNT_ERRC_ROW(network_unreachable);
	HUNT_ERRC_ROW(no_buffer_space);
	HUNT_ERRC_ROW(no_child_process);
	HUNT_ERRC_ROW(no_lock_available);
	HUNT_ERRC_ROW(no_message);
	HUNT_ERRC_ROW(no_protocol_option);
	HUNT_ERRC_ROW(no_space_on_device);
	HUNT_ERRC_ROW(no_such_device_or_address);
	HUNT_ERRC_ROW(no_such_device);
	HUNT_ERRC_ROW(no_such_file_or_directory);
	HUNT_ERRC_ROW(no_such_process);
	HUNT_ERRC_ROW(not_a_directory);
	HUNT_ERRC_ROW(not_a_socket);
	HUNT_ERRC_ROW(not_connected);
	HUNT_ERRC_ROW(not_enough_memory);
	HUNT_ERRC_ROW(operation_in_progress);
	HUNT_ERRC_ROW(operation_not_permitted);
	HUNT_ERRC_ROW(operation_not_supported);
	HUNT_ERRC_ROW(operation_would_block);
	HUNT_ERRC_ROW(permission_denied);
	HUNT_ERRC_ROW(protocol_not_supported);
	HUNT_ERRC_ROW(read_only_file_system);
	HUNT_ERRC_ROW(resource_deadlock_would_occur);
	HUNT_ERRC_ROW(resource_unavailable_try_again);
	HUNT_ERRC_ROW(result_out_of_range);
	HUNT_ERRC_ROW(timed_out);
	HUNT_ERRC_ROW(too_many_files_open_in_system);
	HUNT_ERRC_ROW(too_many_files_open);
	HUNT_ERRC_ROW(too_many_links);
	HUNT_ERRC_ROW(too_many_symbolic_link_levels);
	HUNT_ERRC_ROW(wrong_protocol_type);
#undef HUNT_ERRC_ROW
	return 0;
}
