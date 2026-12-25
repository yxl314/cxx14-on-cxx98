#ifndef _TBB_governor_H
#define _TBB_governor_H

#include "tbb/task_scheduler_init.h"
#include "../rml/include/rml_tbb.h"

#include "tbb_misc.h"
#include "tls.h"

#if __TBB_SURVIVE_THREAD_SWITCH
#include "cilk-tbb-interop.h"
#endif

namespace tbb {
namespace internal {

class market;
class generic_scheduler;
class __TBB_InitOnce;

class governor {
    friend class __TBB_InitOnce;
    friend class market;

    static basic_tls<generic_scheduler*> theTLS;

    static unsigned DefaultNumberOfThreads;

    static rml::tbb_factory theRMLServerFactory;

    static bool UsePrivateRML;

    static const task_scheduler_init *BlockingTSI;

#if TBB_USE_ASSERT
    static bool IsBlockingTerminationInProgress;
#endif

    static bool is_speculation_enabled;

    static void acquire_resources ();

    static void release_resources ();

    static rml::tbb_server* create_rml_server ( rml::tbb_client& );

    static void auto_terminate(void* scheduler);

public:
    static unsigned default_num_threads () {
        return DefaultNumberOfThreads ? DefaultNumberOfThreads :
                                        DefaultNumberOfThreads = AvailableHwConcurrency();
    }
    static generic_scheduler* init_scheduler( unsigned num_threads, stack_size_type stack_size, bool auto_init = false );

    static void terminate_scheduler( generic_scheduler* s, const task_scheduler_init *tsi_ptr );

    static void sign_on(generic_scheduler* s);

    static void sign_off(generic_scheduler* s);

    static bool is_set ( generic_scheduler* s ) { return theTLS.get() == s; }

    static void assume_scheduler( generic_scheduler* s ) { theTLS.set( s ); }

    static generic_scheduler* local_scheduler () {
        generic_scheduler* s = theTLS.get();
        return s ? s : init_scheduler( (unsigned)task_scheduler_init::automatic, 0, true );
    }

    static generic_scheduler* local_scheduler_if_initialized () {
        return theTLS.get();
    }

    static void terminate_auto_initialized_scheduler() {
        auto_terminate( theTLS.get() );
    }

    static void print_version_info ();

    static void initialize_rml_factory ();

    static bool needsWaitWorkers () { return BlockingTSI!=NULL; }

    static void setBlockingTerminate(const task_scheduler_init *tsi);

#if __TBB_SURVIVE_THREAD_SWITCH
    static __cilk_tbb_retcode stack_op_handler( __cilk_tbb_stack_op op, void* );
#endif
    static bool speculation_enabled() { return is_speculation_enabled; }

};

}
}

#endif
