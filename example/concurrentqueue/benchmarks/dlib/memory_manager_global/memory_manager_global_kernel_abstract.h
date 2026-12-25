#undef DLIB_MEMORY_MANAGER_GLOBAl_ABSTRACT_
#ifdef DLIB_MEMORY_MANAGER_GLOBAl_ABSTRACT_

#include "../algs.h"
#include "../memory_manager/memory_manager_kernel_abstract.h"

namespace dlib
{
    template <
        typename T,
        typename factory
        >
    class memory_manager_global
    {

        public:

            typedef typename factory::template return_type<T>::type mm_global_type; 

            typedef T type;

            template <typename U>
            struct rebind {
                typedef memory_manager_global<U,factory> other;
            };

            memory_manager_global(
            );

            virtual ~memory_manager_global(
            ); 

            size_t get_number_of_allocations (
            ) const;

            mm_global_type& get_global_memory_manager (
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
                memory_manager_global& item
            );

        private:

            memory_manager_global(memory_manager_global&);
            memory_manager_global& operator=(memory_manager_global&);
    };

    template <
        typename T,
        typename factory
        >
    inline void swap (
        memory_manager_global<T,factory>& a, 
        memory_manager_global<T,factory>& b 
    ) { a.swap(b); }   

}

#endif


