// 模块私有实现 detail：平台层 support 头的唯一转发点。
// 公共模块头只包含本模块私有实现细节，不直接包含平台/无主 detail。
// 注意：不加 include guard（与 traits_minimal_include.hpp / aligned_buffer_include.hpp
// 等适配头一致，跟随 support 头的 include 语义）。

// cxx14::addressof 的共享实现（T5：由 detail/iterator/ 迁入 support 层）。
#include <cxx14/detail/platform/support/addressof.hpp>
