#undef DLIB_READWRITE_MUTEX_EXTENSIOn_ABSTRACT_
#ifdef DLIB_READWRITE_MUTEX_EXTENSIOn_ABSTRACT_

#include "threads_kernel_abstract.h"

namespace dlib
{

    class read_write_mutex
    {

    public:

        read_write_mutex (
        );

        explicit read_write_mutex (
            unsigned long max_locks
        );

        ~read_write_mutex (
        );

        void lock (
        ) const;

        void unlock (
        ) const;

        unsigned long max_readonly_locks (
        ) const;

        void lock_readonly (
        ) const;

        void unlock_readonly (
        ) const;

    private:
        read_write_mutex(read_write_mutex&);
        read_write_mutex& operator=(read_write_mutex&);
    };

}

#endif


