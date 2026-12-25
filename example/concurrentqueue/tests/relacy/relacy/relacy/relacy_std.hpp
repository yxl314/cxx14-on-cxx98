#ifndef RL_RELACY_STD_HPP
#define RL_RELACY_STD_HPP
#ifdef _MSC_VER
#   pragma once
#endif

#ifdef __GNUC__
#define memory_order std_memory_order
#define atomic std_atomic
#define atomic_flag std_atomic_flag
#endif

#include "relacy.hpp"

#ifdef __GNUC__
#undef memory_order
#undef atomic
#undef atomic_flag
namespace rl {
    using memory_order = ::rl::std_memory_order;
    template<typename T> using atomic = ::rl::std_atomic<T>;
}
#endif

namespace std
{
    using memory_order = rl::memory_order;
    using rl::mo_relaxed;
    using rl::mo_consume;
    using rl::mo_acquire;
    using rl::mo_release;
    using rl::mo_acq_rel;
    using rl::mo_seq_cst;

    using rl::atomic;
    using rl::atomic_thread_fence;
    using rl::atomic_signal_fence;

    using rl::atomic_bool;
    using rl::atomic_address;

    using rl::atomic_char;
    using rl::atomic_schar;
    using rl::atomic_uchar;
    using rl::atomic_short;
    using rl::atomic_ushort;
    using rl::atomic_int;
    using rl::atomic_uint;
    using rl::atomic_long;
    using rl::atomic_ulong;
    using rl::atomic_llong;
    using rl::atomic_ullong;
    using rl::atomic_wchar_t;

    using rl::atomic_intptr_t;
    using rl::atomic_uintptr_t;
    using rl::atomic_size_t;
    using rl::atomic_ptrdiff_t;

    using rl::mutex;
    using rl::recursive_mutex;
    using rl::condition_variable;
    using rl::condition_variable_any;
}

#endif
