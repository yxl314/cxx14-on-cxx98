#ifndef DLIB_TOKENIZER_KERNEl_1_
#define DLIB_TOKENIZER_KERNEl_1_

#include <string>
#include <iosfwd>
#include <climits>
#include "../algs.h"
#include "tokenizer_kernel_abstract.h"

namespace dlib
{

    class tokenizer_kernel_1 
    {

    public:

        enum some_random_name
        {
            END_OF_LINE,
            END_OF_FILE,
            IDENTIFIER,
            CHAR,
            NUMBER,
            WHITE_SPACE
        };

        tokenizer_kernel_1 (        
        );

        virtual ~tokenizer_kernel_1 (
        );

        void clear(
        );

        void set_stream (
            std::istream& in
        );

        bool stream_is_set (
        ) const;

        std::istream& get_stream (
        ) const;

        void get_token (
            int& type,
            std::string& token
        );

        void swap (
            tokenizer_kernel_1& item
        );

        void set_identifier_token (
            const std::string& head,
            const std::string& body
        );

        int peek_type (
        ) const;

        const std::string& peek_token (
        ) const;

        const std::string get_identifier_head (
        ) const;

        const std::string get_identifier_body (
        ) const;

        const std::string lowercase_letters (
        ) const;

        const std::string uppercase_letters (
        ) const;

        const std::string numbers (
        ) const;

    private:

        tokenizer_kernel_1(const tokenizer_kernel_1&);
        tokenizer_kernel_1& operator=(const tokenizer_kernel_1&);


        std::istream* in;
        std::streambuf* streambuf;
        std::string head;
        std::string body;
        bool* headset;
        bool* bodyset;

        mutable std::string next_token;
        mutable int next_type;
        mutable bool have_peeked;
    };    

    inline void swap (
        tokenizer_kernel_1& a, 
        tokenizer_kernel_1& b 
    ) { a.swap(b); }   

}

#ifdef NO_MAKEFILE
#include "tokenizer_kernel_1.cpp"
#endif

#endif

