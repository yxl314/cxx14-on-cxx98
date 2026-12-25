#undef DLIB_STACK_KERNEl_ABSTRACT_
#ifdef DLIB_STACK_KERNEl_ABSTRACT_

#include "../interfaces/enumerable.h"
#include "../interfaces/remover.h"
#include "../serialize.h"
#include "../algs.h"

namespace dlib
{

    template <
        typename T,
        typename mem_manager = default_memory_manager
        >
    class stack : public enumerable<T>,
                  public remover<T>
    {

        public:

            typedef T type;
            typedef mem_manager mem_manager_type;

            stack (
            );

            virtual ~stack (
            ); 

            void clear(
            );

            void push (
                T& item
            );

            void pop (
                T& item
            );

            T& current (
            );

            const T& current (
            ) const;
            
            void swap (
                stack& item
            );


        private:

            stack(stack&);
            stack& operator=(stack&);

    };


    template <
        typename T,
        typename mem_manager
        >
    inline void swap (
        stack<T,mem_manager>& a, 
        stack<T,mem_manager>& b 
    ) { a.swap(b); }  

    template <
        typename T,
        typename mem_manager
        >
    void deserialize (
        stack<T,mem_manager>& item, 
        std::istream& in
    );   
}

#endif

