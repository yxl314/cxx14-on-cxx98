#ifndef CXX14_API_GUARD_WIN32_BAD_PUBLIC_HPP
#define CXX14_API_GUARD_WIN32_BAD_PUBLIC_HPP 1

// 公共模块越权直连 Win32 时间 API：api_guard win32_time_api 必须 FAIL。
#include <windows.h>

inline void api_guard_public_bad_sleep()
{
	::Sleep(0);
}

inline void api_guard_public_bad_qpc()
{
	LARGE_INTEGER counter;
	::QueryPerformanceCounter(&counter);
}

inline void api_guard_public_bad_ft()
{
	FILETIME now;
	::GetSystemTimeAsFileTime(&now);
}

#endif
