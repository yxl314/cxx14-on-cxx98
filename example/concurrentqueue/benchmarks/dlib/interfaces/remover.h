#ifndef DLIB_REMOVER_KERNEl_INTERFACE_
#define DLIB_REMOVER_KERNEl_INTERFACE_

#include <functional>


namespace dlib
{

    template <
        typename T
        >
    class remover 
    {

        public:
            typedef T type;

            virtual ~remover(
            ); 

            virtual void remove_any (
                T& item
            ) = 0;

            virtual size_t size (
            ) const = 0;

        protected:

            remover& operator=(const remover&) {return *this;}
    };

    template <
        typename T,
        typename compare
        >
    class asc_remover : public remover<T>
    {

    public:
        typedef compare compare_type;

    protected:
        asc_remover& operator=(const asc_remover&) {return *this;}
    };

    template <
        typename domain,
        typename range
        >
    class pair_remover 
    {

        public:
            typedef domain domain_type;
            typedef range range_type;

            virtual ~pair_remover(
            ); 

            virtual void remove_any (
                domain& d,
                range& r
            ) = 0;

            virtual size_t size (
            ) const = 0;


        protected:

            pair_remover& operator=(const pair_remover&) {return *this;}


    };

    template <
        typename domain,
        typename range,
        typename compare
        >
    class asc_pair_remover : public pair_remover<domain,range>
    {

    public:
        typedef compare compare_type;

    protected:
        asc_pair_remover& operator=(const asc_pair_remover&) {return *this;}
    };

    template <typename T>
    remover<T>::~remover() {}

    template <typename domain, typename range>
    pair_remover<domain,range>::~pair_remover() {}


}

#endif

