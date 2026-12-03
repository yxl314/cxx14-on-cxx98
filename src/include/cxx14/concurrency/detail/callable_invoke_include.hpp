// 模块私有实现 detail：平台层 support 头的唯一转发点（first batch 归属收口）。
// 公共模块头只包含本模块私有实现细节，不直接包含平台/无主 detail。
// 注意：不加 include guard —— ext_shim/end、debug_pedassert 等头需要按
// 拥有者窗口重复执行（配对 push/pop 与宏定义语义依赖每次 include）。
#include <cxx14/detail/platform/support/callable_invoke.hpp>
