#undef DLIB_RSIGNALER_EXTENSIOn_ABSTRACT_
#ifdef DLIB_RSIGNALER_EXTENSIOn_ABSTRACT_ 

#include "threads_kernel_abstract.h"
#include "rmutex_extension_abstract.h"

namespace dlib
{

    class rsignaler
    {

    public:

        rsignaler (
            const rmutex& associated_mutex
        );


        ~rsignaler (
        );

        void wait (
        ) const;

        bool wait_or_timeout (
            unsigned long milliseconds
        ) const;

        void signal (
        ) const;

        void broadcast (
        ) const;

        const rmutex& get_mutex (
        ) const;


    private:
        rsignaler(rsignaler&);
        rsignaler& operator=(rsignaler&);
    };

}

#endif


