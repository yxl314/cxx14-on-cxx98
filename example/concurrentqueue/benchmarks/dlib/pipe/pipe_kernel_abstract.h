#undef DLIB_PIPE_KERNEl_ABSTRACT_ 
#ifdef DLIB_PIPE_KERNEl_ABSTRACT_ 

#include "../threads.h"

namespace dlib
{

    template <
        typename T
        >
    class pipe 
    {

    public:

        typedef T type;

        explicit pipe (  
            size_t maximum_size
        );

        virtual ~pipe (
        );

        void enable (
        );

        void disable (
        );

        bool is_enabled (
        ) const;

        void empty (
        );

        void wait_until_empty (
        ) const;

        void wait_for_num_blocked_dequeues (
           unsigned long num
        ) const;

        bool is_enqueue_enabled (
        ) const;

        void disable_enqueue (
        );

        void enable_enqueue (
        );

        bool is_dequeue_enabled (
        ) const;

        void disable_dequeue (
        );

        void enable_dequeue (
        );

        size_t max_size (
        ) const;

        size_t size (
        ) const;

        bool enqueue (
            T& item
        );

        bool enqueue (T&& item) { return enqueue(item); }

        bool enqueue_or_timeout (
            T& item,
            unsigned long timeout
        );

        bool enqueue_or_timeout (T&& item, unsigned long timeout) { return enqueue_or_timeout(item,timeout); }

        bool dequeue (
            T& item
        );

        bool dequeue_or_timeout (
            T& item,
            unsigned long timeout
        );

    private:

        pipe(const pipe&);
        pipe& operator=(const pipe&);

    };    

}

#endif

