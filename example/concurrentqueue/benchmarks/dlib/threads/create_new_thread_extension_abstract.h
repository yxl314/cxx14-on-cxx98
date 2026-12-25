#undef DLIB_CREATE_NEW_THREAD_EXTENSIOn_ABSTRACT_
#ifdef DLIB_CREATE_NEW_THREAD_EXTENSIOn_ABSTRACT_ 

#include "threads_kernel_abstract.h"

namespace dlib
{

    template <
        typename T,
        void (T::*funct)()
        >
    bool create_new_thread (
        T& obj
    );

}

#endif



