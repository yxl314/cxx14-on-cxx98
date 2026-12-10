// 模块私有 detail 的唯一转发点：公共模块头只包含本模块私有细节，不直接包含
// 平台/无主 detail。
// 注意：不加 include guard —— 窗口宏头需要按拥有者窗口成对执行。
#include <cxx14/detail/platform/support/cxx98_vocab_end.hpp>
