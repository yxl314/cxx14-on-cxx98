#ifndef YESNO_050328_HPP
#define YESNO_050328_HPP

#include <boost/mpl/bool.hpp>

namespace boost { namespace parameter { namespace aux {

typedef char yes_tag;
typedef char (&no_tag)[2];

yes_tag to_yesno(mpl::true_);
no_tag to_yesno(mpl::false_);

}}}

#endif

