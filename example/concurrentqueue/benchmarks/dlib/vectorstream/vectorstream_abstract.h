#undef DLIB_VECTORStREAM_ABSTRACT_Hh_
#ifdef DLIB_VECTORStREAM_ABSTRACT_Hh_

#include <iostream>
#include <vector>

namespace dlib
{
    class vectorstream : public std::iostream
    {

    public:

        vectorstream (
            std::vector<char>& buffer
        );

        std::istream& seekg (
            std::streampos pos
        );

    };
}

#endif


