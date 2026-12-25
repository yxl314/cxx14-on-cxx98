#ifndef DLIB_CMD_LINE_PARSER_OPTIOn_
#define DLIB_CMD_LINE_PARSER_OPTIOn_

#include <string>

namespace dlib
{

    template <
        typename charT
        >
    class cmd_line_parser_option
    {

    public:

        typedef charT char_type;
        typedef std::basic_string<charT> string_type;

        virtual ~cmd_line_parser_option (
        ) = 0;

        virtual const string_type& name (
        ) const = 0;

        virtual const string_type& group_name (
        ) const = 0;

        virtual const string_type& description (
        ) const = 0;

        virtual unsigned long number_of_arguments( 
        ) const = 0;

        virtual unsigned long count(
        ) const = 0;

        virtual const string_type& argument (
            unsigned long arg = 0,
            unsigned long N = 0
        ) const = 0;

        inline operator bool (
        ) const { return count() > 0; }

    protected:

        cmd_line_parser_option& operator=(const cmd_line_parser_option&){return *this;}

    };

    template < typename charT >
    cmd_line_parser_option<charT>::~cmd_line_parser_option() {}

}

#endif

