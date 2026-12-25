#undef DLIB_BINARY_SEARCH_TREE_KERNEl_ABSTRACT_
#ifdef DLIB_BINARY_SEARCH_TREE_KERNEl_ABSTRACT_

#include "../interfaces/map_pair.h"
#include "../interfaces/enumerable.h"
#include "../interfaces/remover.h"
#include "../serialize.h"
#include "../algs.h"
#include <functional>

namespace dlib 
{

    template <
        typename domain,
        typename range,
        typename mem_manager = default_memory_manager,
        typename compare = std::less<domain>
        >
    class binary_search_tree : public enumerable<map_pair<domain,range> >, 
                               public asc_pair_remover<domain,range,compare>
    {

    public:

        typedef domain domain_type;
        typedef range range_type;
        typedef compare compare_type;
        typedef mem_manager mem_manager_type;

        binary_search_tree(
        );

        virtual ~binary_search_tree(
        ); 

        void clear(
        );

        short height (
        ) const;

        unsigned long count (
            const domain& d
        ) const;

        void add (
            domain& d,
            range& r
        );

        void remove (
            const domain& d,
            domain& d_copy,
            range& r
        );

        void destroy (
            const domain& d
        );

        void remove_last_in_order (
            domain& d,
            range& r
        );

        void remove_current_element (
            domain& d,
            range& r
        );

        void position_enumerator (
            const domain& d
        ) const;

        const range* operator[] (
            const domain& d
        ) const;

        range* operator[] (
            const domain& d
        );

        void swap (
            binary_search_tree& item
        );

    private:

        binary_search_tree(binary_search_tree&);      
        binary_search_tree& operator=(binary_search_tree&);

    };

    template <
        typename domain,
        typename range,
        typename mem_manager,
        typename compare
        >
    inline void swap (
        binary_search_tree<domain,range,mem_manager,compare>& a, 
        binary_search_tree<domain,range,mem_manager,compare>& b 
    ) { a.swap(b); }

    template <
        typename domain,
        typename range,
        typename mem_manager,
        typename compare
        >
    void deserialize (
        binary_search_tree<domain,range,mem_manager,compare>& item, 
        std::istream& in
    );   
}

#endif

