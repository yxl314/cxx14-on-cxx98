#ifndef DLIB_MAP_PAIr_INTERFACE_
#define DLIB_MAP_PAIr_INTERFACE_

namespace dlib
{

    template <
        typename T1,
        typename T2
        >
    class map_pair  
    {

    public:
        typedef T1 key_type;
        typedef T2 value_type;

        virtual ~map_pair(
        )=0;

        virtual const T1& key( 
        ) const =0;

        virtual const T2& value(
        ) const =0;

        virtual T2& value(
        )=0;

    protected:

        map_pair<T1,T2>& operator=(const map_pair<T1,T2>&) {return *this;}

    };

    template <typename T1,typename T2> 
    map_pair<T1,T2>::~map_pair () {}

}

#endif

