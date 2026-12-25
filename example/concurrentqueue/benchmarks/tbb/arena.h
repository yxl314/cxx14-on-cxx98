#ifndef _TBB_arena_H
#define _TBB_arena_H

#include "tbb/tbb_stddef.h"
#include "tbb/atomic.h"

#include "tbb/tbb_machine.h"

#include "scheduler_common.h"
#include "intrusive_list.h"
#include "task_stream.h"
#include "../rml/include/rml_tbb.h"
#include "mailbox.h"
#include "observer_proxy.h"
#include "market.h"
#include "governor.h"
#if __TBB_TASK_ARENA
#include "concurrent_monitor.h"
#endif

namespace tbb {

class task_group_context;
class allocate_root_with_context_proxy;

namespace internal {

struct arena_base : padded<intrusive_list_node> {
    unsigned my_num_workers_allotted;

    atomic<unsigned> my_references;

#if __TBB_TASK_PRIORITY
    volatile intptr_t my_top_priority;

    atomic<unsigned> my_limit;

    task_stream my_task_stream[num_priority_levels];
#else
    task_stream my_task_stream;

    atomic<unsigned> my_limit;
#endif

    int my_num_workers_requested;

    unsigned my_num_slots;

    unsigned my_max_num_workers;

    market* my_market;

    uintptr_t my_aba_epoch;

#if !__TBB_FP_CONTEXT
    __TBB_cpu_ctl_env_t my_cpu_ctl_env;
#endif

#if __TBB_TRACK_PRIORITY_LEVEL_SATURATION
    int my_num_workers_present;
#endif

    tbb::atomic<uintptr_t> my_pool_state;

#if __TBB_TASK_GROUP_CONTEXT
    task_group_context* my_default_ctx;
#endif

#if __TBB_SCHEDULER_OBSERVER
    observer_list my_observers;
#endif

#if __TBB_TASK_PRIORITY
    intptr_t my_bottom_priority;

    uintptr_t my_reload_epoch;

    task* my_orphaned_tasks;

    tbb::atomic<uintptr_t> my_abandonment_epoch;

    tbb::atomic<intptr_t> my_skipped_fifo_priority;
#endif

    bool my_mandatory_concurrency;

#if __TBB_TASK_ARENA
    concurrent_monitor my_exit_monitors;
#endif

#if TBB_USE_ASSERT
    uintptr_t my_guard;
#endif
};

class arena
#if (__GNUC__<4 || __GNUC__==4 && __GNUC_MINOR__==0) && !__INTEL_COMPILER
    : public padded<arena_base>
#else
    : private padded<arena_base>
#endif
{
private:
    friend class generic_scheduler;
    template<typename SchedulerTraits> friend class custom_scheduler;
    friend class governor;
    friend class task_scheduler_observer_v3;
    friend class market;
    friend class tbb::task;
    friend class tbb::task_group_context;
    friend class allocate_root_with_context_proxy;
    friend class intrusive_list<arena>;
    friend class interface7::internal::task_arena_base;
    friend class interface7::internal::delegated_task;
    friend class interface7::internal::wait_task;

    typedef padded<arena_base> base_type;

    arena ( market&, unsigned max_num_workers );

    static arena& allocate_arena( market&, unsigned max_num_workers );

    static int unsigned num_slots_to_reserve ( unsigned max_num_workers ) {
        return max(2u, max_num_workers + 1);
    }

    static int allocation_size ( unsigned max_num_workers ) {
        return sizeof(base_type) + num_slots_to_reserve(max_num_workers) * (sizeof(mail_outbox) + sizeof(arena_slot));
    }

#if __TBB_TASK_GROUP_CONTEXT
    template <typename T>
    bool propagate_task_group_state ( T task_group_context::*mptr_state, task_group_context& src, T new_state );
#endif

    mail_outbox& mailbox( affinity_id id ) {
        __TBB_ASSERT( 0<id, "affinity id must be positive integer" );
        __TBB_ASSERT( id <= my_num_slots, "affinity id out of bounds" );

        return ((mail_outbox*)this)[-(int)id];
    }

    void free_arena ();

    typedef uintptr_t pool_state_t;

    static const pool_state_t SNAPSHOT_EMPTY = 0;

    static const pool_state_t SNAPSHOT_FULL = pool_state_t(-1);

    static bool is_busy_or_empty( pool_state_t s ) { return s < SNAPSHOT_FULL; }

    unsigned num_workers_active( ) {
        return my_references >> 1;
    }

    template<bool Spawned> void advertise_new_work();

    bool is_out_of_work();

    void enqueue_task( task&, intptr_t, FastRandom & );

    void process( generic_scheduler& );

    template<bool is_master>
    inline void on_thread_leaving ( );

#if __TBB_STATISTICS
    void dump_arena_statistics ();
#endif

#if __TBB_TASK_PRIORITY
    inline bool may_have_tasks ( generic_scheduler*, bool& tasks_present, bool& dequeuing_possible );

    void orphan_offloaded_tasks ( generic_scheduler& s );
#endif

#if __TBB_COUNT_TASK_NODES
    intptr_t workers_task_node_count();
#endif

    arena_slot my_slots[1];
};


template<bool is_master>
inline void arena::on_thread_leaving ( ) {
    uintptr_t aba_epoch = my_aba_epoch;
    market* m = my_market;
    __TBB_ASSERT(my_references > int(!is_master), "broken arena reference counter");
    if ( (my_references -= is_master? 1:2 ) == 0 )
        market::try_destroy_arena( m, this, aba_epoch, is_master );
}

template<bool Spawned> void arena::advertise_new_work() {
    if( !Spawned ) {
        if( my_max_num_workers==0 ) {
            my_max_num_workers = 1;
            __TBB_ASSERT(!my_mandatory_concurrency, "");
            my_mandatory_concurrency = true;
            __TBB_ASSERT(!num_workers_active(), "");
            my_pool_state = SNAPSHOT_FULL;
            my_market->adjust_demand( *this, 1 );
            return;
        }
        atomic_fence(); 
    }
    pool_state_t snapshot = my_pool_state;
    if( is_busy_or_empty(snapshot) ) {
        if( my_pool_state.compare_and_swap( SNAPSHOT_FULL, snapshot )==SNAPSHOT_EMPTY ) {
            if( snapshot!=SNAPSHOT_EMPTY ) {
                if( my_pool_state.compare_and_swap( SNAPSHOT_FULL, SNAPSHOT_EMPTY )!=SNAPSHOT_EMPTY ) {
                    return;
                }
            }
            if( Spawned ) {
                if( my_mandatory_concurrency ) {
                    __TBB_ASSERT(my_max_num_workers==1, "");
                    __TBB_ASSERT(!governor::local_scheduler()->is_worker(), "");
                    my_max_num_workers = 0;
                    my_mandatory_concurrency = false;
                    return;
                }
            }
            my_market->adjust_demand( *this, my_max_num_workers );
        }
    }
}

}
}

#endif
