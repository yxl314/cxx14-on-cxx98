#ifndef __TBB_task_scheduler_observer_H
#define __TBB_task_scheduler_observer_H

#include "atomic.h"
#if __TBB_TASK_ARENA
#include "task_arena.h"
#endif

#if __TBB_SCHEDULER_OBSERVER

namespace tbb {
namespace interface6 {
class task_scheduler_observer;
}
namespace internal {

class observer_proxy;
class observer_list;

class task_scheduler_observer_v3 {
    friend class observer_proxy;
    friend class observer_list;
    friend class interface6::task_scheduler_observer;

    observer_proxy* my_proxy;

    atomic<intptr_t> my_busy_count;

public:

    void __TBB_EXPORTED_METHOD observe( bool state=true );

    bool is_observing() const {return my_proxy!=NULL;}

    task_scheduler_observer_v3() : my_proxy(NULL) { my_busy_count.store<relaxed>(0); }

    virtual void on_scheduler_entry( bool  ) {} 

    virtual void on_scheduler_exit( bool  ) {}

    virtual ~task_scheduler_observer_v3() { if(my_proxy) observe(false);}
};

}

#if __TBB_ARENA_OBSERVER
namespace interface6 {
class task_scheduler_observer : public internal::task_scheduler_observer_v3 {
    friend class internal::task_scheduler_observer_v3;
    friend class internal::observer_proxy;
    friend class internal::observer_list;

    static const intptr_t v6_trait = (intptr_t)((~(uintptr_t)0 >> 1) + 1);

    intptr_t my_context_tag;
    enum { global_tag = 0, implicit_tag = 1 };

public:
    task_scheduler_observer( bool local = false ) {
        my_context_tag = local? implicit_tag : global_tag;
    }

#if __TBB_TASK_ARENA
    task_scheduler_observer( task_arena & a) {
        my_context_tag = (intptr_t)&a;
    }
#endif

    virtual ~task_scheduler_observer() { if(my_proxy) observe(false); }

    void observe( bool state=true ) {
        if( state && !my_proxy ) {
            __TBB_ASSERT( !my_busy_count, "Inconsistent state of task_scheduler_observer instance");
            my_busy_count.store<relaxed>(v6_trait);
        }
        internal::task_scheduler_observer_v3::observe(state);
    }

    enum { keep_awake = false, allow_sleep = true };

    virtual bool may_sleep() { return allow_sleep; }
};

}
using interface6::task_scheduler_observer;
#else
typedef tbb::internal::task_scheduler_observer_v3 task_scheduler_observer;
#endif

}

#endif

#endif
