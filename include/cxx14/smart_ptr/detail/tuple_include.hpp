// 模块私有实现 detail：unique_ptr 的 EBO 二元组存储转发点。
//
// cxx14::tuple 的唯一实现在 <cxx14/tuple/tuple.hpp>（tuple 模块公开聚合头，
// 已按 C++98 落地）；本适配头只做转发，保持「公共模块头只包含本模块私有
// detail」的包含纪律。
#include <cxx14/tuple/tuple.hpp>
