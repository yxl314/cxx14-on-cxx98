#ifndef __TBB__x86_eliding_mutex_impl_H
#define __TBB__x86_eliding_mutex_impl_H

#ifndef __TBB_spin_mutex_H
#error Do not #include this internal file directly; use public TBB headers instead.
#endif

#if ( __TBB_x86_32 || __TBB_x86_64 )

namespace tbb {
namespace interface7 {
namespace internal {

template<typename Mutex, bool is_rw>
class padded_mutex;

class x86_eliding_mutex : tbb::internal::mutex_copy_deprecated_and_disabled {
    __TBB_atomic_flag flag;

    friend class padded_mutex<x86_eliding_mutex, false>;

public:
    x86_eliding_mutex() : flag(0) {}

#if __TBB_USE_X86_ELIDING_MUTEX || __TBB_GCC_VERSION < 40000
#else
private:
#endif
    class scoped_lock : tbb::internal::no_copy {
    private:
        x86_eliding_mutex* my_mutex;

    public:
        scoped_lock() : my_mutex(NULL) {}

        scoped_lock( x86_eliding_mutex& m ) : my_mutex(NULL) { acquire(m); }

        void acquire( x86_eliding_mutex& m ) {
            __TBB_ASSERT( !my_mutex, "already holding a lock" );

            my_mutex=&m;
            my_mutex->lock();
        }

        bool try_acquire( x86_eliding_mutex& m ) {
            __TBB_ASSERT( !my_mutex, "already holding a lock" );

            bool result = m.try_lock();
            if( result ) {
                my_mutex = &m;
            }
            return result;
        }

        void release() {
            __TBB_ASSERT( my_mutex, "release on scoped_lock that is not holding a lock" );

            my_mutex->unlock();
            my_mutex = NULL;
        }

        ~scoped_lock() {
            if( my_mutex ) {
                release();
            }
        }
    };
#if __TBB_USE_X86_ELIDING_MUTEX || __TBB_GCC_VERSION < 40000
#else
public:
#endif

    static const bool is_rw_mutex = false;
    static const bool is_recursive_mutex = false;
    static const bool is_fair_mutex = false;

    void lock() {
        __TBB_LockByteElided(flag);
    }

    bool try_lock() {
        return __TBB_TryLockByteElided(flag);
    }

    void unlock() {
        __TBB_UnlockByteElided( flag );
    }
};

}
}
}

#endif

#endif
