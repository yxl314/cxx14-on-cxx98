// 模块私有 detail：平台层 support 头的唯一转发点；公共模块头不直接包含平台/无主 detail。
// 不加 include guard —— ext_shim/end、debug_pedassert 等头需要每次 include 重复执行（配对 push/pop 依赖）。
#include <cxx14/detail/platform/support/cxx98_vocab.hpp>
