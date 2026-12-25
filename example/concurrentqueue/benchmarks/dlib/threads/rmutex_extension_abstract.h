#undef DLIB_RMUTEX_EXTENSIOn_ABSTRACT_
#ifdef DLIB_RMUTEX_EXTENSIOn_ABSTRACT_

#include "threads_kernel_abstract.h"

namespace dlib
{

    class rmutex
    {

    public:

        rmutex (
        );

        ~rmutex (
        );

        unsigned long lock_count (
        ) const;

        void lock (
            unsigned long times = 1
        ) const;

        void unlock (
            unsigned long times = 1
        ) const;


    private:
        rmutex(rmutex&);
        rmutex& operator=(rmutex&);
    };

}

#endif

