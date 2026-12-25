#ifndef _TBB_market_H
#define _TBB_market_H

#include "tbb/tbb_stddef.h"

#include "scheduler_common.h"
#include "tbb/atomic.h"
#include "tbb/spin_rw_mutex.h"
#include "../rml/include/rml_tbb.h"

#include "intrusive_list.h"

#if defined(_MSC_VER) && defined(_Wp64)
    #pragma warning (push)
    #pragma warning (disable: 4244)
#endif

namespace tbb {

class task_group_context;

namespace internal {

class market : no_copy, rml::tbb_client {
    friend class generic_scheduler;
    friend class arena;
    template<typename SchedulerTraits> friend class custom_scheduler;
    friend class tbb::task_group_context;
private:
    friend void ITT_DoUnsafeOneTimeInitialization ();

    typedef intrusive_list<arena> arena_list_type;

    static market* theMarket;

    typedef scheduler_mutex_type global_market_mutex_type;

    static global_market_mutex_type  theMarketMutex;

    intptr_t my_ref_count;

    typedef spin_rw_mutex arenas_list_mutex_type;
    arenas_list_mutex_type my_arenas_list_mutex;

    rml::tbb_server* my_server;

    size_t my_stack_size;

    unsigned my_max_num_workers;

    atomic<unsigned> my_num_workers;

#if __TBB_TASK_PRIORITY
    intptr_t my_global_top_priority;

    intptr_t my_global_bottom_priority;

    uintptr_t my_global_reload_epoch;

    struct priority_level_info {
        arena_list_type arenas;

        arena *next_arena;

        int workers_requested;

        int workers_available;

#if __TBB_TRACK_PRIORITY_LEVEL_SATURATION
        int workers_present;
#endif
    };

    priority_level_info my_priority_levels[num_priority_levels];

#if __TBB_TRACK_PRIORITY_LEVEL_SATURATION
    intptr_t my_lowest_populated_level;
#endif

#else

    arena_list_type my_arenas;

    arena *my_next_arena;

    int my_total_demand;
#endif

    uintptr_t my_arenas_aba_epoch;

#if __TBB_COUNT_TASK_NODES
    atomic<intptr_t> my_task_node_count;
#endif

    market ( unsigned max_num_workers, size_t stack_size );

    static market& global_market ( unsigned max_num_workers, size_t stack_size );

    void destroy ();

    void try_destroy_arena ( arena*, uintptr_t aba_epoch );

#if __TBB_TASK_PRIORITY
    arena* arena_in_need ( arena* prev_arena );

    void update_allotment ( intptr_t highest_affected_priority );

    void update_arena_top_priority ( arena& a, intptr_t newPriority );

    inline void update_global_top_priority ( intptr_t newPriority );

    inline void reset_global_priority ();

    inline void advance_global_reload_epoch () {
        __TBB_store_with_release( my_global_reload_epoch, my_global_reload_epoch + 1 );
    }

    void assert_market_valid () const {
        __TBB_ASSERT( (my_priority_levels[my_global_top_priority].workers_requested > 0
                           && !my_priority_levels[my_global_top_priority].arenas.empty())
                       || (my_global_top_priority == my_global_bottom_priority &&
                           my_global_top_priority == normalized_normal_priority), NULL );
    }

    bool has_any_demand() const {
        for(int p = 0; p < num_priority_levels; p++)
            if( __TBB_load_with_acquire(my_priority_levels[p].workers_requested) > 0 )
                return true;
        return false;
    }

#else

    void update_allotment () {
        if ( my_total_demand )
            update_allotment( my_arenas, my_total_demand, (int)my_max_num_workers );
    }

    arena* arena_in_need (arena*) {
        if(__TBB_load_with_acquire(my_total_demand) <= 0)
            return NULL;
        arenas_list_mutex_type::scoped_lock lock(my_arenas_list_mutex, false);
        return arena_in_need(my_arenas, my_next_arena);
    }
    void assert_market_valid () const {}
#endif

    int num_active_masters () { return 1; }


    void insert_arena_into_list ( arena& a );

    void remove_arena_from_list ( arena& a );

    arena* arena_in_need ( arena_list_type &arenas, arena *&next );

    static void update_allotment ( arena_list_type& arenas, int total_demand, int max_workers );


     version_type version () const { return 0; }

     unsigned max_job_count () const { return my_max_num_workers; }

     size_t min_stack_size () const { return worker_stack_size(); }

     policy_type policy () const { return throughput; }

     job* create_one_job ();

     void cleanup( job& j );

     void acknowledge_close_connection ();

     void process( job& j );

public:
    static arena& create_arena ( unsigned max_num_workers, size_t stack_size );

    static void try_destroy_arena ( market*, arena*, uintptr_t aba_epoch, bool master );

    void detach_arena ( arena& );

    void release ();

    void adjust_demand ( arena&, int delta );

    void prepare_wait_workers() { ++my_ref_count; }

    void wait_workers ();

    size_t worker_stack_size () const { return my_stack_size; }

#if _WIN32||_WIN64
    void register_master( ::rml::server::execution_resource_t& rsc_handle ) {
        __TBB_ASSERT( my_server, "RML server not defined?" );
        my_server->register_master( rsc_handle );
    }

    void unregister_master( ::rml::server::execution_resource_t& rsc_handle ) const {
        my_server->unregister_master( rsc_handle );
    }
#endif

#if __TBB_TASK_GROUP_CONTEXT
    template <typename T>
    bool propagate_task_group_state ( T task_group_context::*mptr_state, task_group_context& src, T new_state );
#endif

#if __TBB_TASK_PRIORITY
    bool lower_arena_priority ( arena& a, intptr_t new_priority, uintptr_t old_reload_epoch );

    bool update_arena_priority ( arena& a, intptr_t new_priority );
#endif

#if __TBB_COUNT_TASK_NODES
    intptr_t workers_task_node_count();

    void update_task_node_count( intptr_t delta ) { my_task_node_count += delta; }
#endif

#if __TBB_TASK_GROUP_CONTEXT
    generic_scheduler* my_workers[1];
#endif

};

#if __TBB_TASK_PRIORITY
    #define BeginForEachArena(a)    \
        arenas_list_mutex_type::scoped_lock arena_list_lock(my_arenas_list_mutex);  \
        for ( intptr_t i = my_global_top_priority; i >= my_global_bottom_priority; --i ) {  \
             \
            arena_list_type &arenas = my_priority_levels[i].arenas;
#else
    #define BeginForEachArena(a)    \
        arena_list_type &arenas = my_arenas; {
#endif

#define ForEachArena(a)     \
    BeginForEachArena(a)    \
        arena_list_type::iterator it = arenas.begin();  \
        for ( ; it != arenas.end(); ++it ) {            \
            arena &a = *it;

#define EndForEach() }}


}
}

#if defined(_MSC_VER) && defined(_Wp64)
    #pragma warning (pop)
#endif

#endif
