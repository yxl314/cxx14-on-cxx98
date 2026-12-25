#undef DLIB_UNICODe_ABSTRACT_H_
#ifdef DLIB_UNICODe_ABSTRACT_H_

#include "../uintn.h"
#include "../error.h"
#include <string>
#include <fstream>

namespace dlib
{

    typedef uint32 unichar;

    typedef std::basic_string<unichar> ustring;

    template <typename T>
    bool is_combining_char(
        const T ch_
    );

    bool is_surrogate(
        unichar ch
    );

    unichar surrogate_pair_to_unichar(
        unichar first, 
        unichar second
    );

    void unichar_to_surrogate_pair(
        unichar ch, 
        unichar& first, 
        unichar& second
    );

    class invalid_utf8_error : public error
    {
    public:
        invalid_utf8_error():error(EUTF8_TO_UTF32) {}
    };

    const ustring convert_utf8_to_utf32 (
        const std::string& str
    );

    const ustring convert_wstring_to_utf32 (
        const std::wstring &wstr
    );

    const std::wstring convert_utf32_to_wstring (
        const ustring &str
    );

    const std::wstring convert_mbstring_to_wstring (
        const std::string &str
    );

    const std::string convert_wstring_to_mbstring (
        const std::wstring &src
    );

    template <
        typename charT
        >
    class basic_utf8_ifstream : public std::basic_istream<charT>
    {

    public:

        basic_utf8_ifstream (
        );

        basic_utf8_ifstream (
            const char* file_name,
            std::ios_base::openmode mode = std::ios::in 
        );

        basic_utf8_ifstream (
            const std::string& file_name,
            std::ios_base::openmode mode = std::ios::in 
        );

        void open(
            const std::string& file_name,
            std::ios_base::openmode mode = std::ios::in 
        );

        void open (
            const char* file_name,
            std::ios_base::openmode mode = std::ios::in 
        );

        void close (
        );
    };

    typedef basic_utf8_ifstream<unichar> utf8_uifstream;
    typedef basic_utf8_ifstream<wchar_t> utf8_wifstream;

}

#endif


