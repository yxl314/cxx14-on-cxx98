#undef DLIB_uNSERIALIZE_ABSTRACT_Hh_
#ifdef DLIB_uNSERIALIZE_ABSTRACT_Hh_

#include "../serialize.h"
#include <iostream>

namespace dlib
{
    class unserialize : public std::istream
    {

    public:

        template <typename T>
        unserialize (
            const T& item,
            std::istream& in 
        );
    };
}

#endif


