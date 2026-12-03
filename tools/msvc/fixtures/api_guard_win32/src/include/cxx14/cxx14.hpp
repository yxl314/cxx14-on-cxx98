#ifndef CXX14_API_GUARD_WIN32_FIXTURE_HPP
#define CXX14_API_GUARD_WIN32_FIXTURE_HPP 1

// api_guard win32_time_api 正向覆盖 fixture（非库代码）。
// 公共模块 -> 必须被 win32_time_api 抓到（违规）；
// detail/platform/os/win32/ -> owner_paths 内，允许。
#include <cxx14/detail/platform/os/win32/fake_win32.hpp>
#include <cxx14/concurrency/bad_win32.hpp>

#endif
