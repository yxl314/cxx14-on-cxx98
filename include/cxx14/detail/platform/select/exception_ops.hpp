#ifndef _CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP
#define _CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP 1

// ===========================================================================
// cxx14/detail/platform/select/exception_ops.hpp —— exception_ptr_ops<id>
//
// 平台层差异优化方案 §4：异常 ABI 的**操作**分发（P4b 实现；P1 只留空骨架）。
//
// 分层边界（重要）
//   1) 本头只声明「ABI 操作原语接口」+ 按 platform_id 的**操作分发**；
//      **不定义 exception_ptr 的存储/布局**。唯一的公开 exception_ptr /
//      nested_exception 壳在业务头 <cxx14/error/exception.hpp>，其内部存储
//      使用 ABI 后端提供的 `exception_ptr_abi_storage` 适配类型（Itanium:
//      单 void*；MSVC: 宿主 std::exception_ptr），公开布局/ABI 保持不变。
//   2) 操作实现（ABI 原语）落在 detail/platform/abi/ 后端：
//        abi/eh.hpp      按归一化宏选 Itanium EH / MSVC EH（含兼容宏）
//        abi/itanium.hpp Itanium ABI 布局/符号/宿主 C++11 ABI 入口 + 原语
//        abi/msvc.hpp    MS EH 记录布局/类型解码/委托 std::exception_ptr + 原语
//      select/ 只做「platform_id → 当前 ABI 原语」的转发，不碰 ABI 细节。
//   3) 为什么特化在 platform_id 上、却统一转到「当前 ABI 原语」：
//      方案 §4 的入口是 exception_ptr_ops<platform_id>；但真正的 ABI 事实由
//      编译器/ABI 轴决定——同一 platform_id 在 -DCXX14_GTHREAD_SINGLE 下仍
//      可能是 Itanium EH（GCC/Clang 单线程）或 MSVC EH（MSVC 单线程）。因此
//      三个特化都转发给**当前构建选中的 ABI 后端**提供的原语，保证
//      platform_id × ABI 的组合都正确，同时保留方案要求的按 ID 特化面
//      （将来若某 OS 后端需要额外操作，可在对应特化里覆盖）。
//   4) 存储契约 storage：指向公开壳的 `exception_ptr_abi_storage` 对象地址——
//        Itanium 后端：单 void* 存储（对象地址 == 存储地址）；
//        MSVC 后端：宿主 std::exception_ptr 存储（vcruntime 的 void* 形参 ABI）。
//      本头不解释存储内容，只透传给 ABI 原语；只有 ABI 后端知道怎么读。
//
// 约束（方案 §规则）：select/ 不出现原始平台宏、平台系统头、裸属性；
// 只消费 detect.hpp 的归一化宏/ID 与 platform.hpp 的 ID/能力值。
// ===========================================================================

#include <cxx14/detail/platform/select/platform_id.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

/* ---------------------------------------------------------------------------
 * 一、ABI 操作原语接口（由 abi/eh.hpp 选中的当前 ABI 后端提供 inline 定义）
 *
 * 为什么要在这里声明：exception_ptr_ops 的定义不能 include 具体 ABI 后端
 * （select/ 与后端解耦；且 platform.hpp 会 include 本头，而 ABI 后端又
 * include platform.hpp，互相 include 会形成逻辑分层倒挂）。正常使用路径：
 *
 *   error/exception.hpp
 *     → <cxx14/detail/platform/abi/eh.hpp>（按 ABI 只 include 一个后端）
 *       → detail/platform/abi/eh.hpp（选 ABI）
 *         → abi/itanium.hpp 或 abi/msvc.hpp（定义本接口 + ABI 布局/符号）
 *
 * 两个 ABI 后端各自实现的语义见 abi/ 下各后端头的「exception_ptr ABI
 * 原语」一节；唯一公开壳只依赖本接口，不依赖具体 ABI 布局。
 * ------------------------------------------------------------------------- */
void exception_ptr_abi_create(void *__storage) throw();
void exception_ptr_abi_copy(void *__dst, const void *__src) throw();
void exception_ptr_abi_assign(void *__dst, const void *__src) throw();
void exception_ptr_abi_move(void *__dst, const void *__src) throw();
void exception_ptr_abi_destroy(void *__storage) throw();
void exception_ptr_abi_swap(void *__lhs, void *__rhs) throw();
bool exception_ptr_abi_equal(const void *__lhs, const void *__rhs) throw();
bool exception_ptr_abi_to_bool(const void *__storage) throw();
void exception_ptr_abi_current(void *__storage) throw();
void exception_ptr_abi_rethrow(const void *__storage);
const void *exception_ptr_abi_type(const void *__storage) throw();

/* ---------------------------------------------------------------------------
 * 二、exception_ptr_ops<platform_id>（方案 §4）
 *
 * 三个特化当前都转发到同一套「当前 ABI 原语」（理由见文件头第 3 条）。
 * 操作集：create/copy/assign/move/destroy/swap/equal/to_bool/current/
 * rethrow/type。只做操作分发：不定义存储、不改变公开布局/ABI、不带运行时
 * 开销（全部 inline 静态成员，正常优化下与直接调用等价）。
 * ------------------------------------------------------------------------- */

/* 操作实现的公共转发体：当前 ABI 后端原语。
 * （非公开接口；三个 platform_id 特化共享，未来某个 OS 后端需要额外操作时
 *  在对应特化里覆盖即可。） */
struct exception_ptr_ops_abi_forward
{
  static void create(void *__storage) throw()
  { exception_ptr_abi_create(__storage); }

  static void copy(void *__dst, const void *__src) throw()
  { exception_ptr_abi_copy(__dst, __src); }

  static void assign(void *__dst, const void *__src) throw()
  { exception_ptr_abi_assign(__dst, __src); }

  static void move(void *__dst, const void *__src) throw()
  { exception_ptr_abi_move(__dst, __src); }

  static void destroy(void *__storage) throw()
  { exception_ptr_abi_destroy(__storage); }

  static void swap(void *__lhs, void *__rhs) throw()
  { exception_ptr_abi_swap(__lhs, __rhs); }

  static bool equal(const void *__lhs, const void *__rhs) throw()
  { return exception_ptr_abi_equal(__lhs, __rhs); }

  static bool to_bool(const void *__storage) throw()
  { return exception_ptr_abi_to_bool(__storage); }

  static void current(void *__storage) throw()
  { exception_ptr_abi_current(__storage); }

  static void rethrow(const void *__storage)
  { exception_ptr_abi_rethrow(__storage); }

  static const void *type(const void *__storage) throw()
  { return exception_ptr_abi_type(__storage); }
};

/* 主模板不定义：未特化 ID 是编译期错误。 */
template<platform_id P>
struct exception_ptr_ops;

/* POSIX 后端（GCC/Clang/MinGW，Itanium EH）：操作转发当前 ABI 原语。 */
template<>
struct exception_ptr_ops<id_posix> : exception_ptr_ops_abi_forward
{
};

/* Win32 后端（MSVC 工具链，MS EH）：操作转发当前 ABI 原语。 */
template<>
struct exception_ptr_ops<id_win32> : exception_ptr_ops_abi_forward
{
};

/* 单线程后端：ABI 由编译/ABI 轴决定（Itanium 或 MSVC），同样转发当前原语。 */
template<>
struct exception_ptr_ops<id_single> : exception_ptr_ops_abi_forward
{
};

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_PLATFORM_SELECT_EXCEPTION_OPS_HPP
