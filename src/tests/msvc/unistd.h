#ifndef CXX14_TESTS_MSVC_UNISTD_H
#define CXX14_TESTS_MSVC_UNISTD_H 1
#include <windows.h>
static __inline int usleep(unsigned usec) {
  Sleep(usec ? (DWORD)((usec + 999) / 1000) : 0);
  return 0;
}
static __inline unsigned sleep(unsigned sec) { Sleep(sec * 1000u); return 0; }
#endif
