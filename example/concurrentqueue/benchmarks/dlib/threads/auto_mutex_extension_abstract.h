#undef DLIB_AUTO_MUTEX_EXTENSIOn_ABSTRACT_
#ifdef DLIB_AUTO_MUTEX_EXTENSIOn_ABSTRACT_

#include "threads_kernel_abstract.h"
#include "rmutex_extension_abstract.h"
#include "read_write_mutex_extension_abstract.h"

namespace dlib
{

    class auto_mutex
    {

    public:

        explicit auto_mutex (
            const mutex& m
        );

        explicit auto_mutex (
            const rmutex& m
        );

        explicit auto_mutex (
            const read_write_mutex& m
        );

        void unlock(
        );

        ~auto_mutex (
        );

    private:
        auto_mutex(auto_mutex&);
        auto_mutex& operator=(auto_mutex&);
    };

    class auto_mutex_readonly
    {

    public:

        explicit auto_mutex_readonly (
            const read_write_mutex& m
        );

        ~auto_mutex_readonly (
        );

        bool has_read_lock (
        );

        bool has_write_lock (
        ); 

        void lock_readonly (
        );

        void lock_write (
        );

        void unlock (
        );

    private:
        auto_mutex_readonly(auto_mutex_readonly&);
        auto_mutex_readonly& operator=(auto_mutex_readonly&);
    };

}

#endif

