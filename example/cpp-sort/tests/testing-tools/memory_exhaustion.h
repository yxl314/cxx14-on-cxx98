#ifndef CPPSORT_TESTSUITE_MEMORY_EXHAUSTION_H_
#define CPPSORT_TESTSUITE_MEMORY_EXHAUSTION_H_

struct scoped_memory_exhaustion
{
    scoped_memory_exhaustion() noexcept;
    ~scoped_memory_exhaustion();
};

#endif
