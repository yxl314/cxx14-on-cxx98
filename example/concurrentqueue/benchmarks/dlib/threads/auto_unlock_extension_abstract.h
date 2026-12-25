#undef DLIB_AUTO_UNLOCK_EXTENSIOn_ABSTRACT_
#ifdef DLIB_AUTO_UNLOCK_EXTENSIOn_ABSTRACT_

#include "threads_kernel_abstract.h"
#include "rmutex_extension_abstract.h"
#include "read_write_mutex_extension_abstract.h"

namespace dlib
{

    class auto_unlock
    {

    public:

        explicit auto_unlock (
            const mutex& m
        );

        explicit auto_unlock (
            const rmutex& m
        );

        explicit auto_unlock (
            const read_write_mutex& m
        );

        ~auto_unlock (
        );

    private:
        auto_unlock(auto_unlock&);
        auto_unlock& operator=(auto_unlock&);
    };

    class auto_unlock_readonly
    {

    public:

        explicit auto_unlock_readonly (
            const read_write_mutex& m
        );

        ~auto_unlock_readonly (
        );

    private:
        auto_unlock_readonly(auto_unlock_readonly&);
        auto_unlock_readonly& operator=(auto_unlock_readonly&);
    };

}

#endif


