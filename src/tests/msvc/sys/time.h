#ifndef CXX14_TESTS_MSVC_SYS_TIME_H
#define CXX14_TESTS_MSVC_SYS_TIME_H 1
#include <winsock2.h>
#include <windows.h>
static __inline int gettimeofday(struct timeval *tv, void *) {
  FILETIME ft;
  ULARGE_INTEGER ui;
  GetSystemTimeAsFileTime(&ft);
  ui.LowPart = ft.dwLowDateTime;
  ui.HighPart = ft.dwHighDateTime;
  /* 100ns since 1601 -> us since epoch */
  ui.QuadPart -= 116444736000000000ULL;
  ui.QuadPart /= 10ULL;
  if (tv) {
    tv->tv_sec = (long)(ui.QuadPart / 1000000ULL);
    tv->tv_usec = (long)(ui.QuadPart % 1000000ULL);
  }
  return 0;
}
#endif
