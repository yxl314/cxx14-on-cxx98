// 模块私有实现 detail：容器支撑层 cxx14::hash 的唯一实体转发点。
// 公共模块头只包含本模块私有实现细节，不直接包含其他模块 detail
// （module_guard cross_module_detail 收口）；本头位于顶层 detail/smart_ptr/
// （与 compare_ops.hpp / unwrap_ref.hpp 同层：smart_ptr 的模块私有实现），
// 因此 config_check 的模块目录审计不会把这条依赖当模块间 include。
// 本头自足、可单头编译（S11）。注意：不加 include guard（与
// smart_ptr/detail/*_include.hpp 适配头一致，跟随 support 头 include 语义）。
//
// cxx14::hash 的唯一实体（主模板 + 全部特化，含 hash<_Tp*> 指针偏特化）：
// 见 BUG-CXX14-003——只包含 functional/container 等单模块聚合头时 hash<T*>
// 也必须可用，故 unique_ptr.hpp 的 hash<unique_ptr<...>> 特化需要完整主模板。
#include <cxx14/detail/container/functional_hash.hpp>
