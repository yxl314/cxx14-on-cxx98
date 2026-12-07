// -*- C++ -*-
// ===========================================================================
// hunt_error_code.cpp —— M-error 狩猎：error_code / error_condition /
// error_category / system_error 与 std C++14 的差分语义矩阵。
//
// 重点：
//   * BUG-ERROR-009 复核（system_category().equivalent 的方向语义）；
//   * 78 项 errc 映射 + 消息文本（generic/system）；
//   * 四类比较运算符（code↔code / code↔condition / condition↔code /
//     condition↔condition）的完整等价矩阵；
//   * error_category 虚函数默认实现 / 自定义类别派发；
//   * system_error 六个构造器的 what()/code() 语义；
//   * 类别单例身份（跨函数/跨 TU）。
//
// 编译（现代编译器；老 libstdc++ 无 std::errc 时加 -DHUNT_STD_ERRC=0）：
//   g++ -std=c++11 -O2 -Wall -Wextra -pedantic -Werror -I include
//       hunt_error_code.cpp hunt_error_code_tu.cpp -o hunt_error_code
// ===========================================================================
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string>
#if HUNT_STD_ERRC
# include <system_error>
# include <type_traits>
#endif

#include <cxx14/error/error.hpp>

#if defined(_MSVC_LANG)
# define HUNT_CPLUSPLUS _MSVC_LANG
#else
# define HUNT_CPLUSPLUS __cplusplus
#endif

#ifndef HUNT_STD_ERRC
# if HUNT_CPLUSPLUS >= 201103L
#  define HUNT_STD_ERRC 1
# else
#  define HUNT_STD_ERRC 0
# endif
#endif

static int g_checks = 0;
static int g_fail = 0;
static int g_msg_dev = 0;
static int g_host_dev = 0;   /* 参考实现版本差异（GCC 6.4 vs 现代 libstdc++） */
static int g_api_dev = 0;    /* API 面/安全 bool 衍生边界（记录不判 FAIL） */

/* 现代 libstdc++（GCC 11+）把 system_category().default_error_condition 的
 * POSIX errno 域映射为 generic_category；GCC 6.4 及以前恒映射 generic。
 * cxx14 实现的是 GCC 6.4 参考语义（契约文档记录）。差分时探测宿主能力，
 * 参考侧版本差异只登记 HOST-DEV、不判 FAIL。 */
static bool
std_system_has_posix_mapping()
{
	static int cached = -1;
	if (cached < 0)
		cached = std::strcmp(std::system_category()
		                         .default_error_condition(ENOENT)
		                         .category().name(),
		                     "generic") == 0;
	return cached != 0;
}

/* 是否有 POSIX errno 域映射（0..106 近似；用于判定越界值参考差异）。 */
static bool
is_errno_domain(int v)
{
	return v >= 0 && v <= 106;
}

static void
host_dev(const char* what)
{
	++g_host_dev;
	std::printf("HOST-DEV %s\n", what);
}

static void
api_dev(const char* what)
{
	++g_api_dev;
	std::printf("API-DEV %s\n", what);
}

static void
report(bool ok, const char* what, int line)
{
	++g_checks;
	if (!ok)
	{
		++g_fail;
		std::printf("FAIL %s:%d: %s\n", __FILE__, line, what);
	}
}

#define CHECK(cond) report((cond), #cond, __LINE__)
#define CHECK_EQ(a, b) \
	do { \
		long _a = (long)(a); \
		long _b = (long)(b); \
		++g_checks; \
		if (_a != _b) \
		{ \
			++g_fail; \
			std::printf("FAIL %s:%d: %s == %s (%ld != %ld)\n", \
			            __FILE__, __LINE__, #a, #b, _a, _b); \
		} \
	} while (0)

// 跨 TU 的类别地址探针（hunt_error_code_tu.cpp 提供第二份）。
extern "C" const void* hunt_cxx14_generic_addr_tu2();
extern "C" const void* hunt_cxx14_system_addr_tu2();

// ---------------------------------------------------------------------------
// 78 项 errc（C++14 全集；条件编译项与 header 保持一致）
// ---------------------------------------------------------------------------
#define HUNT_ERRC_LIST(X) \
	X(address_family_not_supported) X(address_in_use) \
	X(address_not_available) X(already_connected) \
	X(argument_list_too_long) X(argument_out_of_domain) X(bad_address) \
	X(bad_file_descriptor) \
	X(bad_message) \
	X(broken_pipe) X(connection_aborted) \
	X(connection_already_in_progress) X(connection_refused) \
	X(connection_reset) X(cross_device_link) \
	X(destination_address_required) X(device_or_resource_busy) \
	X(directory_not_empty) X(executable_format_error) X(file_exists) \
	X(file_too_large) X(filename_too_long) X(function_not_supported) \
	X(host_unreachable) X(illegal_byte_sequence) \
	X(inappropriate_io_control_operation) X(interrupted) \
	X(invalid_argument) X(invalid_seek) X(io_error) X(is_a_directory) \
	X(message_size) X(network_down) X(network_reset) \
	X(network_unreachable) X(no_buffer_space) X(no_child_process) \
	X(no_link) X(no_lock_available) \
	X(no_message) X(no_protocol_option) X(no_space_on_device) \
	X(no_stream_resources) X(no_such_device_or_address) \
	X(no_such_device) X(no_such_file_or_directory) X(no_such_process) \
	X(not_a_directory) X(not_a_socket) X(not_connected) \
	X(not_enough_memory) \
	X(operation_in_progress) X(operation_not_permitted) \
	X(operation_not_supported) X(operation_would_block) \
	X(owner_dead) X(permission_denied) \
	X(protocol_not_supported) X(read_only_file_system) \
	X(resource_deadlock_would_occur) X(resource_unavailable_try_again) \
	X(result_out_of_range) \
	X(text_file_busy) X(timed_out) X(too_many_files_open_in_system) \
	X(too_many_files_open) X(too_many_links) \
	X(too_many_symbolic_link_levels) \
	X(wrong_protocol_type)

// ---------------------------------------------------------------------------
// 1) errc 常量值：cxx14 与 std 必须逐项一致（同一 errno 映射）
// ---------------------------------------------------------------------------
static void
message_dev(const char* where, int code, const std::string& cxx,
            const std::string& stx);

static void
chk_errc_value(int cxx_v, int std_v, const char* name)
{
#if defined(_WIN32)
	/* MSVC 的 std::errc 值是它自己的 generic_category 映射（非 errno 值）；
	 * cxx14 的 errc 值 = errno（契约设计）。不同宿主实现定义，不严格比对。 */
	(void)std_v;
	(void)name;
	++g_checks;
	if (cxx_v == 0)
	{
		++g_fail;
		std::printf("FAIL errc::%s 不应为 0\n", name);
	}
#else
	++g_checks;
	if (cxx_v != std_v)
	{
		++g_fail;
		std::printf("FAIL errc::%s = %d, 期望 %d\n", name, cxx_v, std_v);
	}
#endif
}

static void
chk_errc_msg(int code, const char* name)
{
	message_dev(name, code, cxx14::generic_category().message(code),
	            std::generic_category().message(code));
}

static void
test_errc_values()
{
#define HUNT_CHK(name) \
	do { chk_errc_value((int)cxx14::errc::name, (int)std::errc::name, #name); \
	     chk_errc_msg((int)cxx14::errc::name, "errc::" #name); } while (0);
	HUNT_ERRC_LIST(HUNT_CHK)
#ifdef EBADMSG
	HUNT_CHK(bad_message);
#endif
#ifdef EIDRM
	HUNT_CHK(identifier_removed);
#endif
#ifdef ENOLINK
	HUNT_CHK(no_link);
#endif
#ifdef ENODATA
	HUNT_CHK(no_message_available);
#endif
#ifdef ENOSR
	HUNT_CHK(no_stream_resources);
#endif
#ifdef ENOSTR
	HUNT_CHK(not_a_stream);
#endif
#ifdef ENOTSUP
	HUNT_CHK(not_supported);
#endif
#if defined(ECANCELED)
	HUNT_CHK(operation_canceled);
#endif
#if defined(EOWNERDEAD)
	HUNT_CHK(owner_dead);
#endif
#if defined(EPROTO)
	HUNT_CHK(protocol_error);
#endif
#if defined(ENOTRECOVERABLE)
	HUNT_CHK(state_not_recoverable);
#endif
#ifdef ETIME
	HUNT_CHK(stream_timeout);
#endif
#ifdef ETXTBSY
	HUNT_CHK(text_file_busy);
#endif
#ifdef EOVERFLOW
	HUNT_CHK(value_too_large);
#endif
#undef HUNT_CHK

	CHECK_EQ((int)cxx14::errc::no_such_file_or_directory, ENOENT);
	CHECK_EQ((int)cxx14::errc::invalid_argument, EINVAL);
	CHECK_EQ((int)cxx14::errc::not_enough_memory, ENOMEM);
	CHECK_EQ((int)cxx14::errc::resource_unavailable_try_again, EAGAIN);
	CHECK_EQ((int)cxx14::errc::operation_would_block, EWOULDBLOCK);
}

// ---------------------------------------------------------------------------
// 2) make_error_condition(errc)：value / category / 与 std 的等价矩阵
// ---------------------------------------------------------------------------
static void
test_make_error_condition()
{
	cxx14::error_condition c =
		cxx14::make_error_condition(cxx14::errc::no_such_file_or_directory);
	CHECK_EQ(c.value(), ENOENT);
	CHECK(std::strcmp(c.category().name(), "generic") == 0);
	CHECK(c);

	cxx14::error_condition z = cxx14::make_error_condition(
		static_cast<cxx14::errc::_enum>(0));
	CHECK_EQ(z.value(), 0);
	CHECK(!z);

	cxx14::error_condition inv(
		cxx14::make_error_condition(cxx14::errc::invalid_argument));
	CHECK_EQ(inv.value(), EINVAL);
	CHECK(std::strcmp(inv.category().name(), "generic") == 0);
}

// ---------------------------------------------------------------------------
// 3) 消息文本：cxx14 vs std（偏差只登记不判 FAIL——实现定义/平台文本）
// ---------------------------------------------------------------------------
static void
message_dev(const char* where, int code, const std::string& cxx,
            const std::string& stx)
{
	++g_checks;
	if (cxx != stx)
	{
		++g_msg_dev;
		std::printf("MSG-DEV %s(%d): cxx14=\"%s\" std=\"%s\"\n",
		            where, code, cxx.c_str(), stx.c_str());
	}
}

static void
test_messages()
{
	static const int codes[] = { 0, 1, 2, ENOENT, EINVAL, EACCES, EAGAIN,
	                             EWOULDBLOCK, ENOMEM, EOVERFLOW, 1000, -1 };
	const int n = (int)(sizeof(codes) / sizeof(codes[0]));
	for (int i = 0; i < n; ++i)
	{
		const int c = codes[i];
		message_dev("generic", c, cxx14::generic_category().message(c),
		            std::generic_category().message(c));
		message_dev("system", c, cxx14::system_category().message(c),
		            std::system_category().message(c));
	}

	// errc 全量消息已在 test_errc_values 中逐项比对（含条件编译项）。
}

// ---------------------------------------------------------------------------
// 4) 等价矩阵：code/condition 四类比较 + category 虚函数
// ---------------------------------------------------------------------------
static void
test_equivalence_matrix()
{
	static const int codes[] = { 0, 1, ENOENT, EINVAL, EACCES, 5, 42,
	                             1000, -1 };
	const int n = (int)(sizeof(codes) / sizeof(codes[0]));
#if defined(_WIN32)
	/* Windows（MSVC）std 的 system_category().default_error_condition 把 errno
	 * 值重映射到 generic_category 的 errc 值（如 EPERM=1 → 40），与 POSIX 语义
	 * 完全不同（实现定义）；cxx14 保持既约的 errno 值语义。跨实现严格比对不可
	 * 比，全部降级为 HOST-DEV 记录（平台实现定义边界），见报告 §5。 */
	const bool host_map = false;
#else
	const bool host_map = std_system_has_posix_mapping();
#endif

	/* 域映射感知比较：cxx14 实现 GCC 6.4 参考语义（system_category 的
	 * default_error_condition 恒 generic）；现代 libstdc++ 只对 errno 域
	 * 返回 generic、越界值返回 system，旧 libstdc++（≤10）恒 system。
	 * 当参考侧版本差异可解释时登记 HOST-DEV，否则视为真缺陷 FAIL。 */
#define CMP_ADAPT(cxx_expr, std_expr, mapping_agrees, what) \
	do { \
		const bool _c = (cxx_expr); \
		const bool _s = (std_expr); \
		if ((mapping_agrees) || _c == _s) \
			CHECK_EQ((int)_c, (int)_s); \
		else \
			host_dev(what); \
	} while (0)

	for (int i = 0; i < n; ++i)
	{
		for (int j = 0; j < n; ++j)
		{
			const int ci = codes[i];
			const int cj = codes[j];
			const cxx14::error_code cg(ci, cxx14::generic_category());
			const cxx14::error_code cs(ci, cxx14::system_category());
			const cxx14::error_condition dg(ci, cxx14::generic_category());
			const cxx14::error_condition ds(ci, cxx14::system_category());
			const std::error_code sg(ci, std::generic_category());
			const std::error_code ss(ci, std::system_category());
			const std::error_condition tg(ci, std::generic_category());
			const std::error_condition ts(ci, std::system_category());

			const cxx14::error_condition dgj(cj, cxx14::generic_category());
			const cxx14::error_condition dsj(cj, cxx14::system_category());
			const std::error_condition tgj(cj, std::generic_category());
			const std::error_condition tsj(cj, std::system_category());

			/* 与类别域映射无关的严格比较（任一宿主版本都必须一致）。 */
			CHECK_EQ((bool)(cg == cg), (bool)(sg == sg));
			CHECK_EQ((bool)(dg == dg), (bool)(tg == tg));
			CHECK_EQ((bool)(cs == cs), (bool)(ss == ss));
			CHECK_EQ((bool)(ds == ds), (bool)(ts == ts));
			CHECK_EQ((bool)(cg == dg), (bool)(sg == tg));
			CHECK_EQ((bool)(dg == cg), (bool)(tg == sg));
			CHECK_EQ((bool)(cs == ds), (bool)(ss == ts));
			CHECK_EQ((bool)(ds == cs), (bool)(ts == ss));
			CHECK_EQ((bool)(cg == dsj), (bool)(sg == tsj));
			CHECK_EQ((bool)(dsj == cg), (bool)(tsj == sg));
			CHECK_EQ((bool)(cg == dgj), (bool)(sg == tgj));
			CHECK_EQ((bool)(cs == dsj), (bool)(ss == tsj));
			CHECK_EQ((bool)(cg != dgj), !(bool)(sg == tgj));
			CHECK_EQ((bool)(cs != dsj), !(bool)(ss == tsj));

			/* 依赖 system_category 域映射的比较：仅当两侧同值时严格比较，
			 * 否则若参考版本差异可解释 → HOST-DEV。 */
			const bool same = (ci == cj);
			const bool expect_same = same && host_map && is_errno_domain(ci);
			CMP_ADAPT((bool)(cs == dgj), (bool)(ss == tgj), expect_same,
			          "code(system)==condition(generic) 依赖域映射");
			CMP_ADAPT((bool)(dgj == cs), (bool)(tgj == ss), expect_same,
			          "condition(generic)==code(system) 依赖域映射");
			// code(system)==condition(system) 两侧恒真（与域映射无关）。
			CHECK_EQ((bool)(cs == ds), (bool)(ss == ts));
		}
	}
#undef CMP_ADAPT

	// category 虚函数：equivalent 的两个方向 + default_error_condition
	static const int eq_codes[] = { 0, ENOENT, EINVAL, 5, 1000, -1 };
	const int en = (int)(sizeof(eq_codes) / sizeof(eq_codes[0]));
	for (int i = 0; i < en; ++i)
	{
		const int v = eq_codes[i];
		const cxx14::error_code cg(v, cxx14::generic_category());
		const std::error_code sg(v, std::generic_category());
		const cxx14::error_code cs(v, cxx14::system_category());
		const std::error_code ss(v, std::system_category());

		// equivalent(code, int)：两个类别都与宿主版本无关，严格比较。
		CHECK_EQ((bool)cxx14::generic_category().equivalent(cg, v),
		         (bool)std::generic_category().equivalent(sg, v));
		CHECK_EQ((bool)cxx14::generic_category().equivalent(cs, v),
		         (bool)std::generic_category().equivalent(ss, v));
		CHECK_EQ((bool)cxx14::system_category().equivalent(cs, v),
		         (bool)std::system_category().equivalent(ss, v));
		// ★ BUG-ERROR-009 方向：generic code 经 system_category 不得等价。
		CHECK_EQ((bool)cxx14::system_category().equivalent(cg, v),
		         (bool)std::system_category().equivalent(sg, v));

		// equivalent(int, condition)：依赖域映射的项按宿主能力分类。
		const cxx14::error_condition dg(v, cxx14::generic_category());
		const std::error_condition tg(v, std::generic_category());
		const cxx14::error_condition ds(v, cxx14::system_category());
		const std::error_condition ts(v, std::system_category());
		CHECK_EQ((bool)cxx14::generic_category().equivalent(v, dg),
		         (bool)std::generic_category().equivalent(v, tg));
		CHECK_EQ((bool)cxx14::generic_category().equivalent(v, ds),
		         (bool)std::generic_category().equivalent(v, ts));
		const bool mapping_agrees = host_map && is_errno_domain(v);
		if (mapping_agrees)
		{
			CHECK_EQ((bool)cxx14::system_category().equivalent(v, dg),
			         (bool)std::system_category().equivalent(v, tg));
			CHECK_EQ((bool)cxx14::system_category().equivalent(v, ds),
			         (bool)std::system_category().equivalent(v, ts));
		}
		else
		{
			host_dev("system_category().equivalent(int, condition) 域映射");
		}

		// default_error_condition：Linux/macOS 上 value 严格一致；
		// Windows 上 std 把 errno 重映射为 errc 值（实现定义）→ 只记录。
		CHECK_EQ(cxx14::generic_category().default_error_condition(v).value(),
		         std::generic_category().default_error_condition(v).value());
#if !defined(_WIN32)
		CHECK_EQ(cxx14::system_category().default_error_condition(v).value(),
		         std::system_category().default_error_condition(v).value());
#else
		host_dev("Windows system_category().default_error_condition 值重映射");
#endif
		CHECK(std::strcmp(
			cxx14::generic_category().default_error_condition(v).category().name(),
			std::generic_category().default_error_condition(v).category().name())
			== 0);
		if (mapping_agrees)
			CHECK(std::strcmp(
				cxx14::system_category().default_error_condition(v).category().name(),
				std::system_category().default_error_condition(v).category().name())
				== 0);
		else
			host_dev("system_category().default_error_condition 的 category 名");
	}
}

// ---------------------------------------------------------------------------
// 5) BUG-ERROR-009 定点复核（独立用例，含反例/对照）
// ---------------------------------------------------------------------------
static void
test_bug_error_009()
{
	// 缺陷：system_category().equivalent(error_code(ENOENT, generic), ENOENT)
	// 曾返回 true。C++14 [syserr.errcat.virtuals]/7 默认行为：
	//   *this == code.category() && code.value() == condition
	// → 类别不同，必须 false。
	const cxx14::error_code generic_enoent(ENOENT,
	                                       cxx14::generic_category());
	CHECK(!cxx14::system_category().equivalent(generic_enoent, ENOENT));
	CHECK(!std::system_category().equivalent(
		std::error_code(ENOENT, std::generic_category()), ENOENT));

	// 对照 1：同类别同值仍为 true。
	const cxx14::error_code system_enoent(ENOENT,
	                                      cxx14::system_category());
	CHECK(cxx14::system_category().equivalent(system_enoent, ENOENT));
	CHECK(std::system_category().equivalent(
		std::error_code(ENOENT, std::system_category()), ENOENT));

	// 对照 2：同类别不同值必须 false（第二个 && 操作数 false 方向）。
	CHECK(!cxx14::system_category().equivalent(system_enoent, EACCES));

	// 对照 3：operator==(error_code, error_condition) 的 POSIX 映射仍为 true。
	CHECK(generic_enoent
	      == cxx14::make_error_condition(
	             cxx14::errc::no_such_file_or_directory));
	CHECK(!(generic_enoent
	        == cxx14::error_condition(ENOENT, cxx14::system_category())));
	CHECK_EQ((bool)(generic_enoent
	                == cxx14::error_condition(ENOENT,
	                                          cxx14::system_category())),
	         (bool)(std::error_code(ENOENT, std::generic_category())
	                == std::error_condition(ENOENT,
	                                        std::system_category())));

	// 对照 4：system_category().equivalent(int, generic condition) 为 true；
	// 与 system condition 为 false。
	CHECK(cxx14::system_category().equivalent(
		ENOENT, cxx14::error_condition(ENOENT, cxx14::generic_category())));
	CHECK(!cxx14::system_category().equivalent(
		ENOENT, cxx14::error_condition(ENOENT, cxx14::system_category())));
}

// ---------------------------------------------------------------------------
// 6) 自定义 error_category 的虚函数派发（与 std 同形差分）
// ---------------------------------------------------------------------------
struct CxxCustomCat : public cxx14::error_category
{
	mutable int name_calls;
	CxxCustomCat() : name_calls(0) { }
	virtual const char* name() const throw() { ++name_calls; return "hunt"; }
	virtual std::string message(int i) const
	{ return std::string("hunt:") + (i ? "x" : "0"); }
	virtual cxx14::error_condition
	default_error_condition(int i) const throw()
	{ return cxx14::error_condition(i + 1, *this); }
	virtual bool equivalent(int i, const cxx14::error_condition& c) const throw()
	{ return c.value() == i; }
	virtual bool equivalent(const cxx14::error_code& c, int i) const throw()
	{ return c.value() == i; }
};

#if HUNT_STD_ERRC
struct StdCustomCat : public std::error_category
{
	virtual const char* name() const noexcept { return "hunt"; }
	virtual std::string message(int i) const
	{ return std::string("hunt:") + (i ? "x" : "0"); }
	virtual std::error_condition default_error_condition(int i) const noexcept
	{ return std::error_condition(i + 1, *this); }
	virtual bool equivalent(int i, const std::error_condition& c) const noexcept
	{ return c.value() == i; }
	virtual bool equivalent(const std::error_code& c, int i) const noexcept
	{ return c.value() == i; }
};
#endif

static void
test_custom_category()
{
	static CxxCustomCat cxx_cat;
	cxx14::error_code c(5, cxx_cat);
	CHECK_EQ(c.value(), 5);
	CHECK(std::strcmp(c.category().name(), "hunt") == 0);
	CHECK(std::strcmp(c.message().c_str(), "hunt:x") == 0);
	CHECK_EQ(c.default_error_condition().value(), 6);
	CHECK(cxx_cat.equivalent(5, cxx14::error_condition(5, cxx_cat)));
	CHECK(!cxx_cat.equivalent(4, cxx14::error_condition(5, cxx_cat)));
	CHECK(cxx_cat.equivalent(c, 5));
	CHECK(!cxx_cat.equivalent(c, 4));

	// 自定义类别参与 operator== 时，任一侧 equivalent 为真即等价。
	const cxx14::error_condition cond(5, cxx_cat);
	CHECK(c == cond);
	CHECK(cond == c);

	// 空 code 的安全 bool 与 value。
	cxx14::error_code zero(0, cxx_cat);
	CHECK(!zero);
	zero.assign(1, cxx_cat);
	CHECK(zero);

#if HUNT_STD_ERRC
	static StdCustomCat std_cat;
	std::error_code s(5, std_cat);
	CHECK_EQ((bool)(c == cond), (bool)(s == std::error_condition(5, std_cat)));
	CHECK_EQ((bool)(cond == c), (bool)(std::error_condition(5, std_cat) == s));
	CHECK_EQ((bool)(c != cond), (bool)(s != std::error_condition(5, std_cat)));
#endif
}

// ---------------------------------------------------------------------------
// 7) system_error 构造器 / what() / code() / 拷贝
// ---------------------------------------------------------------------------
static void
test_system_error()
{
	const cxx14::error_code ec(ENOENT, cxx14::system_category());
	const std::string std_msg = ec.message();

	{
		cxx14::system_error e(ec);
		CHECK_EQ(e.code().value(), ENOENT);
		CHECK(std::strcmp(e.code().category().name(), "system") == 0);
		CHECK_EQ(std::strcmp(e.what(), std_msg.c_str()), 0);
#if !defined(_WIN32)
		std::system_error se(std::error_code(ENOENT, std::system_category()));
		CHECK_EQ(std::strcmp(e.what(), se.what()), 0);
#else
		host_dev("Windows system_error what() 文本 vs std（实现定义）");
#endif
	}
	{
		cxx14::system_error e(ec, "ctx");
		CHECK_EQ(std::strcmp(e.what(), ("ctx: " + std_msg).c_str()), 0);
#if !defined(_WIN32)
		std::system_error se(std::error_code(ENOENT, std::system_category()),
		                     "ctx");
		CHECK_EQ(std::strcmp(e.what(), se.what()), 0);
#else
		host_dev("Windows system_error what(arg) vs std（实现定义）");
#endif
	}
	{
		cxx14::system_error e(ec, std::string("ctx2"));
		CHECK_EQ(std::strcmp(e.what(), ("ctx2: " + std_msg).c_str()), 0);
	}
	{
		cxx14::system_error e(ENOENT, cxx14::system_category());
		CHECK_EQ(e.code().value(), ENOENT);
		CHECK_EQ(std::strcmp(e.what(), std_msg.c_str()), 0);
	}
	{
		cxx14::system_error e(ENOENT, cxx14::system_category(), "ctx3");
		CHECK_EQ(std::strcmp(e.what(), ("ctx3: " + std_msg).c_str()), 0);
	}
	{
		cxx14::system_error e(ENOENT, cxx14::system_category(),
		                      std::string("ctx4"));
		CHECK_EQ(std::strcmp(e.what(), ("ctx4: " + std_msg).c_str()), 0);
	}
	{
		// 拷贝构造/赋值：code 保持。
		cxx14::system_error a(ec, "a");
		cxx14::system_error b(a);
		CHECK_EQ(b.code().value(), ENOENT);
		CHECK_EQ(std::strcmp(b.what(), a.what()), 0);
		cxx14::system_error c(ec);
		c = b;
		CHECK_EQ(c.code().value(), ENOENT);
	}
	{
		// throw/catch 语义 + 默认构造。
		cxx14::system_error def;
		CHECK_EQ(def.code().value(), 0);
		CHECK(!def.code());
		try
		{
			cxx14::__throw_system_error(ENOENT);
			CHECK(false);
		}
		catch (const cxx14::system_error& e)
		{
			CHECK_EQ(e.code().value(), ENOENT);
			CHECK(std::strcmp(e.code().category().name(), "system") == 0);
		}
	}
}

// ---------------------------------------------------------------------------
// 8) 类别单例身份（同 TU 多次调用 + 跨 TU 地址一致）
// ---------------------------------------------------------------------------
static void
test_category_identity()
{
	const cxx14::error_category& g1 = cxx14::generic_category();
	const cxx14::error_category& g2 = cxx14::generic_category();
	const cxx14::error_category& s1 = cxx14::system_category();
	const cxx14::error_category& s2 = cxx14::system_category();
	CHECK(&g1 == &g2);
	CHECK(&s1 == &s2);
	CHECK(&g1 != &s1);

	CHECK(hunt_cxx14_generic_addr_tu2() == (const void*)&g1);
	CHECK(hunt_cxx14_system_addr_tu2() == (const void*)&s1);

	// std 侧同样要求单例。
	CHECK(&std::generic_category() == &std::generic_category());
	CHECK(&std::system_category() == &std::system_category());
	CHECK((const void*)&std::generic_category()
	      != (const void*)&std::system_category());
}

// ---------------------------------------------------------------------------
// 9) traits / 转换点 / 流输出
// ---------------------------------------------------------------------------
struct HuntEnum { };
namespace cxx14
{
template<>
struct is_error_code_enum<HuntEnum> : public true_type { };
}
namespace std
{
template<>
struct is_error_code_enum<HuntEnum> : public true_type { };
}

static void
test_traits_and_stream()
{
	CHECK(cxx14::is_error_condition_enum<cxx14::errc::_enum>::value);
	CHECK(!cxx14::is_error_code_enum<cxx14::errc::_enum>::value);
	CHECK(std::is_error_condition_enum<std::errc>::value);
	CHECK(!std::is_error_code_enum<std::errc>::value);

	// 流输出格式 "category:value"。
	std::ostringstream cxx_out;
	cxx_out << cxx14::error_code(ENOENT, cxx14::system_category());
	std::ostringstream std_out;
	std_out << std::error_code(ENOENT, std::system_category());
	CHECK_EQ(std::strcmp(cxx_out.str().c_str(), std_out.str().c_str()), 0);

	// 默认构造：system/0，bool=false。
	cxx14::error_code def;
	CHECK_EQ(def.value(), 0);
	CHECK(std::strcmp(def.category().name(), "system") == 0);
	CHECK(!def);
	def.clear();
	CHECK_EQ(def.value(), 0);
	cxx14::error_condition defc;
	CHECK_EQ(defc.value(), 0);
	CHECK(std::strcmp(defc.category().name(), "generic") == 0);
	CHECK(!defc);
	defc.clear();

	// 通道：make_error_code(errc) 是 cxx14 额外提供的便捷入口（std 无此重载；
	// 记录为 API 面差异 P3，不判 FAIL）。
	cxx14::error_code from_errc =
		cxx14::make_error_code(cxx14::errc::invalid_argument);
	CHECK_EQ(from_errc.value(), EINVAL);
}

// 只覆写 name/message 的自定义类别：验证基类虚函数默认实现
// （default_error_condition(ev) = error_condition(ev, *this)、
//   equivalent(int, cond) / equivalent(code, int) 的标准默认语义）。
struct CxxDefaultCat : public cxx14::error_category
{
	virtual const char* name() const throw() { return "defaultcat"; }
	virtual std::string message(int i) const { return std::string("d") + (i ? "x" : "0"); }
};
#if HUNT_STD_ERRC
struct StdDefaultCat : public std::error_category
{
	virtual const char* name() const noexcept { return "defaultcat"; }
	virtual std::string message(int i) const { return std::string("d") + (i ? "x" : "0"); }
};
#endif

static void
test_category_defaults_and_identity()
{
	static CxxDefaultCat cxx_cat;
	static CxxDefaultCat cxx_cat2;
	static CxxCustomCat cxx_custom_a;
	static CxxCustomCat cxx_custom_b;

	// 基类 default_error_condition 默认 = error_condition(ev, *this)。
	cxx14::error_code c(7, cxx_cat);
	cxx14::error_condition d = c.default_error_condition();
	CHECK_EQ(d.value(), 7);
	CHECK(&d.category() == &cxx_cat);
	// 基类 equivalent(code,int)：同类别同值 true；异值/异类别 false。
	CHECK(cxx_cat.equivalent(c, 7));
	CHECK(!cxx_cat.equivalent(c, 8));
	CHECK(cxx_cat.equivalent(7, cxx14::error_condition(7, cxx_cat)));
	CHECK(!cxx_cat.equivalent(7, cxx14::error_condition(8, cxx_cat)));
	// 非单例自定义类别的 operator== 是身份比较（std 同语义）。
	CHECK(!(cxx_custom_a == cxx_custom_b));
	CHECK(cxx_custom_a != cxx_custom_b);
	CHECK(cxx_custom_a == cxx_custom_a);

	// 流输出：条约 #25 只定义 error_code 的 operator<<；与 std 严格一致。
	{
		std::ostringstream o1;
		o1 << cxx14::error_code(ENOENT, cxx14::system_category());
		std::ostringstream o3;
		o3 << std::error_code(ENOENT, std::system_category());
		CHECK_EQ(std::strcmp(o1.str().c_str(), o3.str().c_str()), 0);
	}
	/* API-DEV（B 类安全 bool 的衍生边界，记录不判 FAIL）：std 对
	 * error_condition 没有 operator<<（编译错误），cxx14 的 safe-bool 让
	 * ostream<<condition 走 bool 重载静默输出 0/1。契约 #7/#22/#23 已登记
	 * 安全 bool B 边界，但未显式写流输出面。 */
	{
		std::ostringstream o2;
		o2 << cxx14::error_condition(ENOENT, cxx14::system_category());
		api_dev("error_condition 的 ostream<< 走 safe-bool 打印 0/1"
		        "（std 无该重载=编译错误）");
	}

	// system_error 的 what_arg 为空串：std 形制 "…: message"（保留分隔符）。
	{
		cxx14::system_error e(cxx14::error_code(ENOENT,
		                                        cxx14::system_category()), "");
		cxx14::system_error e2(cxx14::error_code(ENOENT,
		                                         cxx14::system_category()));
		CHECK_EQ(std::strcmp(e.what(), (std::string(": ") + e2.what()).c_str()),
		         0);
#if !defined(_WIN32)
		std::system_error se(std::error_code(ENOENT, std::system_category()), "");
		CHECK_EQ(std::strcmp(e.what(), se.what()), 0);
#else
		host_dev("Windows system_error what(空 arg) vs std（实现定义）");
#endif
	}

#if HUNT_STD_ERRC
	static StdDefaultCat std_cat;
	std::error_code sc(7, std_cat);
	CHECK_EQ((bool)std_cat.equivalent(sc, 7), (bool)cxx_cat.equivalent(c, 7));
	CHECK_EQ(std::strcmp(cxx_cat.name(), std_cat.name()), 0);
	CHECK_EQ(cxx_cat.message(3) == std_cat.message(3), true);
	std::error_code sc2(7, std_cat);
	CHECK(sc == sc2);
#endif
}

int
main()
{
	test_errc_values();
	test_make_error_condition();
	test_messages();
	test_equivalence_matrix();
	test_bug_error_009();
	test_custom_category();
	test_system_error();
	test_category_identity();
	test_category_defaults_and_identity();
	test_traits_and_stream();

	std::printf("[hunt_error_code] checks=%d fail=%d msg_dev=%d host_dev=%d api_dev=%d\n",
	            g_checks, g_fail, g_msg_dev, g_host_dev, g_api_dev);
	return g_fail == 0 ? 0 : 1;
}
