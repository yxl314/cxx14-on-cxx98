#ifndef _TBB_tbb_main_H
#define _TBB_tbb_main_H

#include "tbb/atomic.h"

namespace tbb {

namespace internal {

void DoOneTimeInitializations ();

class __TBB_InitOnce {
    friend void DoOneTimeInitializations();
    friend void ITT_DoUnsafeOneTimeInitialization ();

    static atomic<int> count;

    static void acquire_resources();

    static void release_resources();

    static bool InitializationDone;

    static __TBB_atomic_flag InitializationLock;

public:
    static void lock()   { __TBB_LockByte( InitializationLock ); }

    static void unlock() { __TBB_UnlockByte( InitializationLock ); }

    static bool initialization_done() { return __TBB_load_with_acquire(InitializationDone); }

    __TBB_InitOnce() { add_ref(); }

    ~__TBB_InitOnce() {
        remove_ref();
        if( initialization_done() ) {
            remove_ref();  
        }
    } 
    static void add_ref();

    static void remove_ref();
};


}

}

#endif
