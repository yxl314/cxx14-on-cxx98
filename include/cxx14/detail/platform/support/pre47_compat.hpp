#ifndef CXX14_PRE47_COMPAT_HPP
#define CXX14_PRE47_COMPAT_HPP 1

#ifndef __ATOMIC_RELAXED
# define __ATOMIC_RELAXED 0
# define __ATOMIC_CONSUME 1
# define __ATOMIC_ACQUIRE 2
# define __ATOMIC_RELEASE 3
# define __ATOMIC_ACQ_REL 4
# define __ATOMIC_SEQ_CST 5
#endif

#if CXX14_COMPILER_GNU_BEFORE_4007
# ifndef __is_final
#  define __is_final(_Tp) 0
# endif
#endif

#endif
