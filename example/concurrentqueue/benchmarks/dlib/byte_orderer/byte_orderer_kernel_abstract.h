#undef DLIB_BYTE_ORDEREr_ABSTRACT_ 
#ifdef DLIB_BYTE_ORDEREr_ABSTRACT_

#include "../algs.h"

namespace dlib
{

    class byte_orderer 
    {

    public:

        byte_orderer (        
        );

        virtual ~byte_orderer (
        );

        bool host_is_big_endian (
        ) const;

        bool host_is_little_endian (
        ) const;

        template <
            typename T
            >
        void host_to_network (
            T& item
        ) const;

        template <
            typename T
            >
        void network_to_host (
            T& item
        ) const;

        template <
            typename T
            >
        void host_to_big (
            T& item
        ) const;

        template <
            typename T
            >
        void big_to_host (
            T& item
        ) const;

        template <
            typename T
            >
        void host_to_little (
            T& item
        ) const;

        template <
            typename T
            >
        void little_to_host (
            T& item
        ) const;

    };    
}

#endif

