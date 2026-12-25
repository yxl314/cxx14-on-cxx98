#undef DLIB_THREAD_SPECIFIC_DATA_EXTENSIOn_ABSTRACT_
#ifdef DLIB_THREAD_SPECIFIC_DATA_EXTENSIOn_ABSTRACT_

#include "threads_kernel_abstract.h"

namespace dlib
{

    template <
        typename T
        >
    class thread_specific_data
    {
    public:

        thread_specific_data (
        );

        ~thread_specific_data (
        );

        T& data (
        );

        const T& data (
        ) const;

    private:
        thread_specific_data(thread_specific_data&);
        thread_specific_data& operator=(thread_specific_data&);
    };

}

#endif


