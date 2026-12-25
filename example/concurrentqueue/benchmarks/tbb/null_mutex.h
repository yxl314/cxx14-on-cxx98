#ifndef __TBB_null_mutex_H
#define __TBB_null_mutex_H

#include "tbb_stddef.h"

namespace tbb {
    
class null_mutex : internal::mutex_copy_deprecated_and_disabled {
public:   
    class scoped_lock : internal::no_copy {   
    public:   
        scoped_lock() {}
        scoped_lock( null_mutex& ) {}   
        ~scoped_lock() {}
        void acquire( null_mutex& ) {}
        bool try_acquire( null_mutex& ) { return true; }
        void release() {}
    };
  
    null_mutex() {}
    
    static const bool is_rw_mutex = false;   
    static const bool is_recursive_mutex = true;
    static const bool is_fair_mutex = true;
};  

}

#endif
