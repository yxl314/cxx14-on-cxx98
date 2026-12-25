#undef DLIB_CIRCULAR_BuFFER_ABSTRACT_Hh_
#ifdef DLIB_CIRCULAR_BuFFER_ABSTRACT_Hh_

#include "../algs.h"
#include "../serialize.h"

namespace dlib
{

    template <
        typename T
        >
    class circular_buffer
    {

    public:
        typedef default_memory_manager mem_manager_type;
        typedef T value_type;
        typedef T type;

        circular_buffer(
        );

        explicit circular_buffer(
            unsigned long s
        );

        void clear (
        );

        T& operator[] ( 
            unsigned long i
        ) const;

        const T& operator[] ( 
            unsigned long i
        ) const;

        void resize(
            unsigned long new_size
        ); 

        void assign(
            unsigned long new_size, 
            const T& value
        ); 

        unsigned long size(
        ) const; 

        T& front(
        );

        const T& front(
        ) const;

        T& back(
        );

        const T& back(
        ) const;

        void push_front(
            const T& value
        );

        void push_back(
            const T& value
        );

        void swap (
            circular_buffer& item
        );

    };

    template <
        typename T
        >
    void swap (
        circular_buffer<T>& a, 
        circular_buffer<T>& b 
    ) { a.swap(b); }   

    template <
        typename T
        >
    void serialize (
        const circular_buffer<T>& item, 
        std::ostream& out 
    );   

    template <
        typename T
        >
    void deserialize (
        circular_buffer<T>& item, 
        std::istream& in
    );   

    template <
        typename T
        >
    const matrix_exp mat (
        const circular_buffer<T>& m 
    );

}

#endif


