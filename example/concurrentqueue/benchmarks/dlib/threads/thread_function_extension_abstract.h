#undef DLIB_THREAD_FUNCTIOn_ABSTRACT_
#ifdef DLIB_THREAD_FUNCTIOn_ABSTRACT_ 

#include "threads_kernel_abstract.h"

namespace dlib
{

    class thread_function 
    {
    public:

        template <typename F>
        thread_function (
            F funct
        );

        template <typename F, typename T1>
        thread_function (
            F funct,
            T1 arg1
        );

        template <typename F, typename T1, typename T2>
        thread_function (
            F funct,
            T1 arg1,
            T2 arg2
        );

        template <typename F, typename T1, typename T2, typename T3>
        thread_function (
            F funct,
            T1 arg1,
            T2 arg2,
            T3 arg3
        );

        template <typename F, typename T1, typename T2, typename T3, typename T4>
        thread_function (
            F funct,
            T1 arg1,
            T2 arg2,
            T3 arg3,
            T4 arg4
        );

        ~thread_function (
        );

        bool is_alive (
        ) const;

        void wait (
        ) const;

    private:

        thread_function(thread_function&);
        thread_function& operator=(thread_function&);
    };

}

#endif


