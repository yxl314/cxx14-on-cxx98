// 模块私有 detail 的唯一转发点：公共模块头只包含本模块私有细节，不直接包含
// 平台/无主 detail。
// 本适配头无独立语义（只做路径收口）；被转发的 support 头自带 include guard，
// 重复包含幂等。
#include <cxx14/detail/platform/support/traits_minimal.hpp>
