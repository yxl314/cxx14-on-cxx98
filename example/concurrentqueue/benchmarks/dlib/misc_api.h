#ifndef DLIB_MISC_APi_
#define DLIB_MISC_APi_

#include "platform.h"

#ifdef WIN32
#include "misc_api/windows.h"
#endif

#ifndef WIN32
#include "misc_api/posix.h"
#endif

#include "misc_api/misc_api_shared.h"

#endif

