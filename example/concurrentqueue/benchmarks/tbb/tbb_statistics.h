#ifndef _TBB_tbb_statistics_H
#define _TBB_tbb_statistics_H

#include "tbb/tbb_stddef.h"

#ifndef __TBB_STATISTICS
#define __TBB_STATISTICS 0
#endif

#if __TBB_STATISTICS

#include <string.h>

#define __TBB_STATISTICS_STDOUT 1

#define __TBB_STATISTICS_TOTALS_ONLY 1

#define __TBB_STATISTICS_EARLY_DUMP 1

#define GATHER_STATISTIC(x) (x)

namespace tbb {
namespace internal {

enum statistics_groups {
    sg_task_allocation = 0x01,
    sg_task_execution = 0x02,
    sg_stealing = 0x04,
    sg_affinity = 0x08,
    sg_arena = 0x10,
    sg_market = 0x20,
    sg_prio = 0x40,
    sg_prio_ex = 0x80,
    sg_end
};

const uintptr_t __TBB_ActiveStatisticsGroups = sg_task_execution | sg_stealing | sg_affinity | sg_arena | sg_market;

struct statistics_counters {
    typedef long counter_type;

    counter_type active_tasks;
    counter_type free_list_length;
    counter_type big_tasks;
    
    counter_type tasks_executed;
    counter_type spawns_bypassed;
    
    counter_type steals_committed;
    counter_type steals_failed;
    counter_type thieves_conflicts;
    counter_type thief_backoffs;

    counter_type mails_received;
    counter_type proxies_executed;
    counter_type proxies_stolen;
    counter_type proxies_bypassed;
    counter_type affinity_ignored;

    counter_type gate_switches;
    counter_type arena_roundtrips;
    counter_type avg_arena_concurrency;
    counter_type avg_assigned_workers;

    counter_type market_roundtrips;

    counter_type arena_prio_switches;
    counter_type market_prio_switches;
    counter_type arena_prio_resets;
    counter_type prio_ref_fixups;
    counter_type avg_arena_prio;
    counter_type avg_market_prio;

    counter_type prio_winnowings;
    counter_type prio_reloads;
    counter_type prio_orphanings;
    counter_type prio_tasks_offloaded;
    counter_type prio_tasks_reloaded;

    statistics_counters() { reset(); }

    void reset () { memset( this, 0, sizeof(statistics_counters) ); }

    counter_type& field ( size_t index ) { return reinterpret_cast<counter_type*>(this)[index]; }

    const counter_type& field ( size_t index ) const { return reinterpret_cast<const counter_type*>(this)[index]; }

    static size_t size () { return sizeof(statistics_counters) / sizeof(counter_type); }

    const statistics_counters& operator += ( const statistics_counters& rhs ) {
        for ( size_t i = 0; i < size(); ++i )
            field(i) += rhs.field(i);
        return *this;
    }
};

static const size_t workers_counters_total = (size_t)-1;
static const size_t arena_counters_total = (size_t)-2;

void dump_statistics ( const statistics_counters& c, size_t id );

}
}

#else

#define GATHER_STATISTIC(x) ((void)0)

#endif

#endif
