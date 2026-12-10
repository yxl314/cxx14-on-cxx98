/* type_traits · 「经典集 + 无现代构造/转换内建 + 无表达式 SFINAE」后端配置测试。
 *
 * 本 TU 在现代 GCC 上模拟该档位：暖好系统头 + gtest 后，`#undef __has_builtin`
 * 并把 __GNUC__ 降到 4.x，再 include 库头 → 平台探测落到 CXX14_TT_CLASSIC=1，
 * 拷贝构造近似走 copy_construct_probe 乐观判真分支（type_traits.hpp 的 #else）。
 * 可移植性：仅在「real GCC 且非 clang/MSVC、__GNUC__>=5」时启用模拟；
 * 其它编译器退化为普通黑盒冒烟用例（保证跨机不误红）。
 */

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include <gtest/gtest.h>

#if defined(__GNUC__) && !defined(__clang__) && !defined(_MSC_VER) \
	&& (__GNUC__ >= 5)
#define CXX14_TT_SIM_CLASSIC_ONLY 1
/* 在伪造 __GNUC__=4.4 之前记录"真实 GCC>=5"：后面的 -Wlong-long 定点抑制
 * 必须按真实版本判定（伪造后 __GNUC__ 恒为 4，条件永远不成立）。 */
#define CXX14_TT_SIM_REAL_GNUC_GE5 1
/* 关掉宿主精确探测，并伪造 GCC 4.x 版本，让平台层选择经典集 + 保守近似。
 * `#undef __has_builtin` 的告警下沉到 no_has_builtin.hpp（system_header）。 */
#include "oracle/no_has_builtin.hpp"
#undef __GNUC__
#define __GNUC__ 4
#undef __GNUC_MINOR__
#define __GNUC_MINOR__ 4
#undef __GNUC_PATCHLEVEL__
#define __GNUC_PATCHLEVEL__ 7
#endif

/* 经典/近似档会实例化 __has_trivial_* / __has_nothrow_* 内建；
 * Clang 17 已弃用 → 局部压掉 -Wdeprecated-builtins（GCC 面无该告警组）。 */
#if defined(__clang__) && defined(__clang_major__) && (__clang_major__ >= 15)
# pragma clang diagnostic push
# pragma clang diagnostic ignored "-Wdeprecated-builtins"
#endif
/* 本 TU 伪造 __GNUC__=4.4，平台层据此走 GCC4.4 回退档
 * （无 #pragma GCC diagnostic push/pop，只有 __extension__），但真实编译器是
 * GCC5+/11，其 -pedantic 对 long long 仍报 -Wlong-long。平台层被"降级模拟"时
 * 无法同时识别真实版本 → 测试侧对真实现代 GCC 定点抑制该告警（仅本 TU，
 * 不涉及库头；其余 TU 的平台层告警抑制照常生效）。 */
#if defined(CXX14_TT_SIM_REAL_GNUC_GE5)
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wlong-long"
#endif
#include <cxx14/type_traits/type_traits.hpp>

#include "static_contract_matrix.hpp"
#include "legacy_config_matrix.hpp"
#if defined(CXX14_TT_SIM_REAL_GNUC_GE5)
# pragma GCC diagnostic pop
#endif
#if defined(__clang__) && defined(__clang_major__) && (__clang_major__ >= 15)
# pragma clang diagnostic pop
#endif

TEST(TypeTraitsClassicOnlyBackend, ConservativeApproximationContract)
{
	/* 编译期矩阵已在 include 时完成检查（legacy_config_matrix.hpp 的
	 * 乐观判真/不可引用类型守卫段）；这里补运行时冒烟。 */
	EXPECT_TRUE((cxx14::is_same<int, int>::value));
	EXPECT_FALSE((cxx14::is_same<int, long>::value));
#if defined(CXX14_TT_SIM_CLASSIC_ONLY)
	/* 模拟档位：无表达式 SFINAE → 私有拷贝构造乐观判真（文档化 B 类边界）。 */
	EXPECT_TRUE(
		(cxx14::is_copy_constructible<tt_static_matrix::no_copy>::value));
#endif
}
