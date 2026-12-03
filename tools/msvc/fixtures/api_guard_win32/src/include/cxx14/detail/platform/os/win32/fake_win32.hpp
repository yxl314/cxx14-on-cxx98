#ifndef CXX14_API_GUARD_WIN32_OWNER_HPP
#define CXX14_API_GUARD_WIN32_OWNER_HPP 1

// owner_paths = cxx14/detail/platform/os/win32/：这里允许出现 Win32 时间原语。
#include <windows.h>

inline void api_guard_owner_win32_ok()
{
	::Sleep(0);
	LARGE_INTEGER counter;
	::QueryPerformanceCounter(&counter);
	FILETIME now;
	::GetSystemTimeAsFileTime(&now);
}

#endif
