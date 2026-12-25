#undef DLIB_SLIDING_BUFFER_KERNEl_ABSTRACT_
#ifdef DLIB_SLIDING_BUFFER_KERNEl_ABSTRACT_

#include "../algs.h"
#include "../interfaces/enumerable.h"
#include "../serialize.h"

namespace dlib
{

    template <
        typename T
        >
    class sliding_buffer : public enumerable<T>
    {

    public:

        typedef T type;

        sliding_buffer (
        );

        virtual ~sliding_buffer (
        );

        void clear(
        );

        void set_size (
            unsigned long exp_size
        );

        void rotate_left (
            unsigned long amount
        );

        void rotate_right (
            unsigned long amount
        );

        unsigned long get_element_id (
            unsigned long index
        ) const;

        unsigned long get_element_index (
            unsigned long element_id 
        ) const;

        const T& operator[] (
            unsigned long index
        ) const;

        T& operator[] (
            unsigned long index
        );

        void swap (
            sliding_buffer<T>& item
        );

    private:

        sliding_buffer(sliding_buffer<T>&);
        sliding_buffer<T>& operator=(sliding_buffer<T>&);

    };      

    template <
        typename T
        >
    void swap (
        sliding_buffer<T>& a, 
        sliding_buffer<T>& b 
    ) { a.swap(b); }   

    template <
        typename T
        >
    void deserialize (
        sliding_buffer<T>& item, 
        std::istream& in
    );   

}

#endif

