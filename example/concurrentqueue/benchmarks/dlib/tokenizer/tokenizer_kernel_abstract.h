#undef DLIB_TOKENIZER_KERNEl_ABSTRACT_
#ifdef DLIB_TOKENIZER_KERNEl_ABSTRACT_

#include <string>
#include <ioswfd>

namespace dlib
{

    class tokenizer 
    {

    public:

        enum 
        {
            END_OF_LINE,
            END_OF_FILE,
            IDENTIFIER,
            CHAR,
            NUMBER,
            WHITE_SPACE
        };

        tokenizer (        
        );

        virtual ~tokenizer (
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

        int peek_type (
        ) const;

        const std::string& peek_token (
        ) const;

        void set_identifier_token (
            const std::string& head,
            const std::string& body
        );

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

        void swap (
            tokenizer& item
        );

    private:

        tokenizer(const tokenizer&);
        tokenizer& operator=(const tokenizer&);

    };    

    inline void swap (
        tokenizer& a, 
        tokenizer& b 
    ) { a.swap(b); }   

}

#endif

