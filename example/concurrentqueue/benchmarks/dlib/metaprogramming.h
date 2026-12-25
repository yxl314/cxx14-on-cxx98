#ifndef DLIB_METApROGRAMMING_Hh_
#define DLIB_METApROGRAMMING_Hh_

#include "algs.h"

namespace dlib
{

    template <size_t... n>
    struct compile_time_integer_list 
    {

        template <size_t m>
        struct push_back
        {
            typedef compile_time_integer_list<n..., m> type;
        };
    };

    template <size_t max>
    struct make_compile_time_integer_range
    {

        typedef typename make_compile_time_integer_range<max-1>::type::template push_back<max>::type type;
    };
    template <> struct make_compile_time_integer_range<0> { typedef compile_time_integer_list<> type; };

    namespace impl
    {
        template <
            typename Funct, 
            typename... Args,
            typename int_<decltype(std::declval<Funct>()(std::declval<Args>()...))>::type = 0
            >
        bool call_if_valid (
            special_,
            Funct&& f, Args&&... args
        ) 
        {  
            f(std::forward<Args>(args)...);
            return true;
        }

        template <
            typename Funct, 
            typename... Args
            >
        bool call_if_valid (
            general_,
            Funct&& , Args&&...
        ) { return false; }
    }

    template <typename Funct, typename... Args>
    bool call_if_valid(Funct&& f, Args&&... args) 
    {
        return impl::call_if_valid(special_(), f, std::forward<Args>(args)...);
    }

}

#endif


