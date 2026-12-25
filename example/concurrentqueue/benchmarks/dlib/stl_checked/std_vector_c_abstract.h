#undef DLIB_STD_VECTOr_C_ABSTRACT_H_
#ifdef DLIB_STD_VECTOr_C_ABSTRACT_H_

#include <vector>
#include <algorithm>
#include "../assert.h"

namespace dlib
{

    template <
        typename T,
        typename Allocator = std::allocator<T>
        >
    class std_vector_c : public std::vector<T,Allocator>
    {

        typedef typename std::vector<T,Allocator> base_type;
    public:
        typedef typename Allocator::reference         reference;
        typedef typename Allocator::const_reference   const_reference;
        typedef typename base_type::iterator          iterator;       
        typedef typename base_type::const_iterator    const_iterator; 
        typedef typename base_type::size_type         size_type;      
        typedef typename base_type::difference_type   difference_type;
        typedef T                                     value_type;
        typedef Allocator                             allocator_type;
        typedef typename Allocator::pointer           pointer;
        typedef typename Allocator::const_pointer     const_pointer;
        typedef std::reverse_iterator<iterator>       reverse_iterator;
        typedef std::reverse_iterator<const_iterator> const_reverse_iterator;


        explicit std_vector_c(
            const Allocator& alloc = Allocator()
        );

        explicit std_vector_c (
            size_type n, 
            const T& value = T(),
            const Allocator& alloc = Allocator()
        );

        template <typename InputIterator>
        std_vector_c (
            InputIterator first,
            InputIterator last,
            const Allocator& alloc = Allocator()
        );

        std_vector_c(
            const std::vector<T,Allocator>& x
        );

        std_vector_c<T,Allocator>& operator= (
            const std::vector<T,Allocator>& x
        );

        template <typename InputIterator>
        void assign(
            InputIterator first, 
            InputIterator last
        );

        void assign(
            size_type n, 
            const T& value 
        ); 

        allocator_type get_allocator(
        ) const;
        
        iterator begin(
        );
        
        const_iterator begin(
        ) const;

        iterator end(
        ); 

        const_iterator end(
        ) const;

        reverse_iterator rbegin(
        );

        const_reverse_iterator rbegin(
        ) const;
        
        reverse_iterator rend(
        );

        const_reverse_iterator rend(
        ) const; 

        size_type size(
        ) const;  

        size_type max_size(
        ) const;

        void resize(
            size_type sz, 
            T c = T()
        );

        size_type capacity(
        ) const;

        bool empty(
        ) const; 

        void reserve(
            size_type n
        ); 

        const_reference at(
            size_type n
        ) const; 

        reference at(
            size_type n
        ); 

        void push_back(
            const T& x
        ); 

        void swap(
            std_vector_c<T,Allocator>& x
        );

        void clear(
        ); 

        reference operator[](
            size_type n
        ); 

        const_reference operator[](
            size_type n
        ) const;

        reference front(
        );

        const_reference front(
        ) const;

        reference back(
        );

        const_reference back(
        ) const;

        void pop_back(
        );

        iterator insert(
            iterator position, 
            const T& x
        );

        void insert(
            iterator position, 
            size_type n, 
            const T& x
        );

        template <typename InputIterator>
        void insert(
            iterator position,
            InputIterator first, 
            InputIterator last
        );

        iterator erase(
            iterator position
        ); 

        iterator erase(
            iterator first, 
            iterator last
        );

    };

    template <typename T, typename alloc>
    void serialize (
        const std_vector_c<T,alloc>& item,
        std::ostream& out
    );

    template <typename T, typename alloc>
    void deserialize (
        std_vector_c<T, alloc>& item,
        std::istream& in
    );

}

#endif


