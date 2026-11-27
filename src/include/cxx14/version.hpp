#ifndef _CXX14_VERSION_HPP
#define _CXX14_VERSION_HPP 1

// cxx14 版本标识。
//
// 库本体是 header-only；版本串的实现放在 src/src/libs.cpp（唯一 TU），
// 让下游可以用 cxx14::smart_ptr_module_version() 确认链接到的实现版本。

namespace cxx14
{

// 版本标识，实现在 src/src/libs.cpp。
const char *smart_ptr_module_version();

} // namespace cxx14

#endif // _CXX14_VERSION_HPP
