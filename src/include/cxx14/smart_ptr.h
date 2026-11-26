#ifndef _CXX14_SMART_PTR_H
#define _CXX14_SMART_PTR_H 1

// cxx14::smart_ptr 伞头（基线：GCC 6.4 libstdc++ 的智能指针实现，
// 命名空间 std -> cxx14）。三个基础模块接入后，本头将改为包含自研模块。

#include "bits/unique_ptr.h"
#include "bits/shared_ptr.h"
#include "bits/shared_ptr_atomic.h"

namespace cxx14
{

// 版本标识，实现在 src/src/libs.cpp。
const char *smart_ptr_module_version();

} // namespace cxx14

#endif // _CXX14_SMART_PTR_H
