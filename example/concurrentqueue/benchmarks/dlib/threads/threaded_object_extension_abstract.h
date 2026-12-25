#undef DLIB_THREADED_OBJECT_EXTENSIOn_ABSTRACT_
#ifdef DLIB_THREADED_OBJECT_EXTENSIOn_ABSTRACT_ 

#include "threads_kernel_abstract.h"

namespace dlib
{

    class threaded_object
    {

    public:

        threaded_object (
        );

        virtual ~threaded_object (
        );

        bool is_running (
        ) const;

        bool is_alive (
        ) const;

        void wait (
        ) const;

        void start (
        );

        void set_respawn (
        );

        bool should_respawn (
        ) const;

        void restart (
        );

        void pause (
        );

        void stop (
        );

    protected:

        bool should_stop (
        ) const;

    private:

        virtual void thread (
        ) = 0;

        threaded_object(threaded_object&);
        threaded_object& operator=(threaded_object&);
    };

}

#endif

