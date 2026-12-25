#ifndef DLIB_TOKENIZEr_
#define DLIB_TOKENIZEr_

#include "tokenizer/tokenizer_kernel_1.h"
#include "tokenizer/tokenizer_kernel_c.h"


namespace dlib
{

    class tokenizer
    {
        tokenizer() {}


    public:
        
        typedef     tokenizer_kernel_1
                    kernel_1a;
        typedef     tokenizer_kernel_c<kernel_1a>
                    kernel_1a_c;
          

    };
}

#endif

