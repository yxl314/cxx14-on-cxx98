#ifndef DLIB_IS_KINd_H_
#define DLIB_IS_KINd_H_

#include <vector>

namespace dlib
{

    struct default_is_kind_value { static const bool value = false; };

    template <typename T>
    struct is_graph : public default_is_kind_value
    {
    };

    template <typename T>
    struct is_directed_graph : public default_is_kind_value
    {
    };

    template <typename T, typename helper = void>
    struct is_matrix : public default_is_kind_value  
    {

        ASSERT_ARE_SAME_TYPE(helper,void);
    };

    template <typename T>
    struct is_array2d : public default_is_kind_value  
    {
    };

    template <typename T>
    struct is_array : public default_is_kind_value  
    {
    };

    template <typename T>
    struct is_std_vector : public default_is_kind_value  
    {
    };

    template <typename T>
    struct is_pair : public default_is_kind_value  
    {
    };

    template <typename T>
    struct is_rand : public default_is_kind_value  
    {
    };

    template <typename T>
    struct is_config_reader : public default_is_kind_value  
    {
    };

    template <typename T, typename alloc> 
    struct is_std_vector<std::vector<T,alloc> >         { const static bool value = true; };
    template <typename T> struct is_std_vector<T&>      { const static bool value = is_std_vector<T>::value; };
    template <typename T> struct is_std_vector<const T&>{ const static bool value = is_std_vector<T>::value; };
    template <typename T> struct is_std_vector<const T> { const static bool value = is_std_vector<T>::value; };

    template <typename T, typename U>
    struct is_pair<std::pair<T,U> > { const static bool value = true; };

}

#endif

