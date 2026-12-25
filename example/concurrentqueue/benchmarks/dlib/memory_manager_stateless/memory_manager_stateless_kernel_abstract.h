#undef DLIB_MEMORY_MANAGER_STATELESs_ABSTRACT_
#ifdef DLIB_MEMORY_MANAGER_STATELESs_ABSTRACT_

#include "../algs.h"
#include <memory>

namespace dlib
{
    template <
        typename T
        >
    class memory_manager_stateless
    {

        public:

            typedef T type;
            const static bool is_stateless = true;

            template <typename U>
            struct rebind {
                typedef memory_manager_stateless<U> other;
            };

            memory_manager_stateless(
            );

            virtual ~memory_manager_stateless(
            ); 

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
                memory_manager_stateless& item
            );

            std::unique_ptr<T> extract(
                T* item
            );

            std::unique_ptr<T[]> extract_array(
                T* item
            );

        private:

            memory_manager_stateless(memory_manager_stateless&);
            memory_manager_stateless& operator=(memory_manager_stateless&);
    };

    template <
        typename T
        >
    inline void swap (
        memory_manager_stateless<T>& a, 
        memory_manager_stateless<T>& b 
    ) { a.swap(b); }   

}

#endif


