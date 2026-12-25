#undef DLIB_THREADS_KERNEl_ABSTRACT_
#ifdef DLIB_THREADS_KERNEl_ABSTRACT_

namespace dlib
{

    thread_id_type get_thread_id (
    );

    bool is_dlib_thread (
        thread_id_type id = get_thread_id()
    );

    template <
        typename T
        >
    void register_thread_end_handler (
        T& obj,
        void (T::*handler)()
    );

    template <
        typename T
        >
    void unregister_thread_end_handler (
        T& obj,
        void (T::*handler)()
    );

    bool create_new_thread (
        void (*funct)(void*),
        void* param
    );

    class mutex
    {

    public:

        mutex (
        );

        ~mutex (
        );

        void lock (
        ) const;

        void unlock (
        ) const;


    private:
        mutex(mutex&);
        mutex& operator=(mutex&);
    };

    class signaler
    {

    public:

        signaler (
            const mutex& associated_mutex
        );


        ~signaler (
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

        const mutex& get_mutex (
        ) const;

    private:
        signaler(signaler&);
        signaler& operator=(signaler&);
    };

}

#endif

