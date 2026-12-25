#undef DLIB_MEMORY_MANAGER_KERNEl_ABSTRACT_
#ifdef DLIB_MEMORY_MANAGER_KERNEl_ABSTRACT_

#include "../algs.h"

namespace dlib
{
    template <
        typename T
        >
    class memory_manager
    {

        public:

            typedef T type;

            template <typename U>
            struct rebind {
                typedef memory_manager<U> other;
            };

            memory_manager(
            );

            virtual ~memory_manager(
            ); 

            size_t get_number_of_allocations (
            ) const;
 
            T* allocate (
            );

            void deallocate (
                T* item
            );

            T* allocate_array (
                size_t size
            );

            void deallocate_array (
                T* item
            );

            void swap (
                memory_manager& item
            );

        private:

            memory_manager(memory_manager&);
            memory_manager& operator=(memory_manager&);
    };

    template <
        typename T
        >
    inline void swap (
        memory_manager<T>& a, 
        memory_manager<T>& b 
    ) { a.swap(b); }   

}

#endif

