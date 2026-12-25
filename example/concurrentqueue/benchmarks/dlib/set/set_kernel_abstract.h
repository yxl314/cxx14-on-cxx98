#undef DLIB_SET_KERNEl_ABSTRACT_
#ifdef DLIB_SET_KERNEl_ABSTRACT_

#include "../interfaces/enumerable.h"
#include "../interfaces/remover.h"
#include "../serialize.h"
#include "../algs.h"
#include <functional>

namespace dlib
{

    template <
        typename T,
        typename mem_manager = default_memory_manager,
        typename compare = std::less<T>
        >
    class set : public enumerable<const T>,
                public asc_remover<T,compare>
    {

        public:

            typedef T type;
            typedef compare compare_type;
            typedef mem_manager mem_manager_type;

            set(
            );

            virtual ~set(
            ); 

            void clear(
            );

            void add (
                T& item
            );

            bool is_member (
                const T& item
            ) const;

            void remove (
                const T& item,
                T& item_copy
            );

            void destroy (
                const T& item
            );

            void swap (
                set& item
            );
    
        private:

            set(set&);
            set& operator=(set&);

    };

    template <
        typename T,
        typename mem_manager,
        typename compare
        >
    inline void swap (
        set<T,mem_manager,compare>& a, 
        set<T,mem_manager,compare>& b 
    ) { a.swap(b); }   

    template <
        typename T,
        typename mem_manager,
        typename compare
        >
    void deserialize (
        set<T,mem_manager,compare>& item, 
        std::istream& in
    );   
}

#endif

