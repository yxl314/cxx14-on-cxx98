#ifndef _TBB_mailbox_H
#define _TBB_mailbox_H

#include "tbb/tbb_stddef.h"
#include "tbb/cache_aligned_allocator.h"

#include "scheduler_common.h"
#include "tbb/atomic.h"

namespace tbb {
namespace internal {

struct task_proxy : public task {
    static const intptr_t      pool_bit = 1<<0;
    static const intptr_t   mailbox_bit = 1<<1;
    static const intptr_t location_mask = pool_bit | mailbox_bit;
    intptr_t task_and_tag;

    task_proxy *__TBB_atomic next_in_mailbox;

    mail_outbox* outbox;

    static bool is_shared ( intptr_t tat ) {
        return (tat & location_mask) == location_mask;
    }

    static task* task_ptr ( intptr_t tat ) {
        return (task*)(tat & ~location_mask);
    }

    template<intptr_t from_bit>
    inline task* extract_task () {
        __TBB_ASSERT( prefix().extra_state == es_task_proxy, "Normal task misinterpreted as a proxy?" );
        intptr_t tat = __TBB_load_with_acquire(task_and_tag);
        __TBB_ASSERT( tat == from_bit || (is_shared(tat) && task_ptr(tat)),
            "Proxy's tag cannot specify both locations if the proxy "
            "was retrieved from one of its original locations" );
        if ( tat != from_bit ) {
            const intptr_t cleaner_bit = location_mask & ~from_bit;
            if ( as_atomic(task_and_tag).compare_and_swap(cleaner_bit, tat) == tat ) {
                return task_ptr(tat);
            }
        }
        __TBB_ASSERT( task_and_tag == from_bit, "Empty proxy cannot contain non-zero task pointer" );
        poison_pointer(outbox);
        poison_pointer(next_in_mailbox);
        poison_value(task_and_tag);
        return NULL;
    }
};

class unpadded_mail_outbox {
protected:
    typedef task_proxy*__TBB_atomic proxy_ptr;

    proxy_ptr my_first;

    proxy_ptr* __TBB_atomic my_last;

    bool my_is_idle;
};

class mail_outbox : padded<unpadded_mail_outbox> {

    task_proxy* internal_pop() {
        task_proxy* const first = __TBB_load_relaxed(my_first);
        if( !first )
            return NULL;
        __TBB_control_consistency_helper();
        if( task_proxy* second = first->next_in_mailbox ) {
            my_first = second;
        } else {
            my_first = NULL;
            if( as_atomic(my_last).compare_and_swap(&my_first,&first->next_in_mailbox) == &first->next_in_mailbox )
            {
                __TBB_ASSERT(!first->next_in_mailbox,NULL);
            } else {
                atomic_backoff backoff;
                while( !(second = first->next_in_mailbox) ) backoff.pause();
                my_first = second;
            }
        }
        return first;
    }
public:
    friend class mail_inbox;

    void push( task_proxy& t ) {
        __TBB_ASSERT(&t, NULL);
        t.next_in_mailbox = NULL; 
        proxy_ptr * const link = (proxy_ptr *)__TBB_FetchAndStoreW(&my_last,(intptr_t)&t.next_in_mailbox);
        __TBB_store_relaxed(*link, &t);
    }

    bool empty() {
        return __TBB_load_relaxed(my_first) == NULL;
    }

    void construct() {
        __TBB_ASSERT( sizeof(*this)==NFS_MaxLineSize, NULL );
        __TBB_ASSERT( !my_first, NULL );
        __TBB_ASSERT( !my_last, NULL );
        __TBB_ASSERT( !my_is_idle, NULL );
        my_last=&my_first;
        suppress_unused_warning(pad);
    }

    intptr_t drain() {
        intptr_t k = 0;
        for( ; task_proxy* t = my_first; ++k ) {
            my_first = t->next_in_mailbox;
            NFS_Free((char*)t - task_prefix_reservation_size);
        }
        return k;  
    }

    bool recipient_is_idle() {
        return my_is_idle;
    }
};

class mail_inbox {
    mail_outbox* my_putter;
public:
    mail_inbox() : my_putter(NULL) {}

    void attach( mail_outbox& putter ) {
        __TBB_ASSERT(!my_putter,"already attached");
        my_putter = &putter;
    }
    void detach() {
        __TBB_ASSERT(my_putter,"not attached");
        my_putter = NULL;
    }
    task_proxy* pop() {
        return my_putter->internal_pop();
    }
    bool empty() {
        return my_putter->empty();
    }
    void set_is_idle( bool value ) {
        if( my_putter ) {
            __TBB_ASSERT( my_putter->my_is_idle || value, "attempt to redundantly mark mailbox as not idle" );
            my_putter->my_is_idle = value;
        }
    }
    bool is_idle_state ( bool value ) const {
        return !my_putter || my_putter->my_is_idle == value;
    }

#if DO_ITT_NOTIFY
    void* outbox() const {return my_putter;}
#endif  
};

}
}

#endif
