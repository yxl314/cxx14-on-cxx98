#undef DLIB_ARRAY_KERNEl_ABSTRACT_
#ifdef DLIB_ARRAY_KERNEl_ABSTRACT_

#include "../interfaces/enumerable.h"
#include "../serialize.h"
#include "../algs.h"

namespace dlib
{

    template <
        typename T,
        typename mem_manager = default_memory_manager 
        >
    class array : public enumerable<T>
    {

        public:

            typedef T type;
            typedef T value_type;
            typedef mem_manager mem_manager_type;

            array (
            );

            explicit array (
                size_t new_size
            );

            ~array (
            ); 

            array(
                array&& item
            );

            array& operator=(
                array&& item
            );

            void clear (
            );

            const T& operator[] (
                size_t pos
            ) const;
            
            T& operator[] (
                size_t pos
            );

            void set_size (
                size_t size
            );

            size_t max_size(
            ) const;

            void set_max_size(
                size_t max
            );

            void swap (
                array<T>& item
            );
            
            void sort (
            );

            void resize (
                size_t new_size
            );

            
            const T& back (
            ) const;

            T& back (
            );

            void pop_back (
                T& item
            );

            void pop_back (
            );

            void push_back (
                T& item
            );

            void push_back (T&& item) { push_back(item); }

            typedef T* iterator;
            typedef const T* const_iterator;

            iterator begin(
            );

            const_iterator begin(
            ) const;

            iterator end(
            );

            const_iterator end(
            ) const;

        private:

            array(array<T>&);
            array<T>& operator=(array<T>&);

    };

    template <
        typename T
        >
    inline void swap (
        array<T>& a, 
        array<T>& b 
    ) { a.swap(b); }

    template <
        typename T
        >
    void serialize (
        const array<T>& item, 
        std::ostream& out 
    );   

    template <
        typename T 
        >
    void deserialize (
        array<T>& item, 
        std::istream& in
    );   

}

#endif

