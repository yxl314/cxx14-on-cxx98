#include "stdafx.h"


#ifdef RL_TEST
#define ATOMIC(x) rl::atomic<x>
#define VAR(x) rl::var<x>
#define ATOMIC_FETCH_ADD(x, v) x($).fetch_add(v)
#define ATOMIC_COMPARE_EXCHANGE(x, c, v) x($).compare_exchange(c, v)
#define LOAD_ACQ(x) x($).load(rl::memory_order_acquire)
#define STORE_REL(x, v) x($).store(v, rl::memory_order_release)
#else
#define ATOMIC(x) x volatile
#define VAR(x) x
#define ATOMIC_FETCH_ADD(x, v) _InterlockedExchangeAdd((long*)&x, v)
#define ATOMIC_COMPARE_EXCHANGE(x, c, v) interlocked_compare_exchange(x, c, v)
#define LOAD_ACQ(x) x
#define STORE_REL(x, v) x = v

template<typename T>
bool interlocked_compare_exchange(T& x, T& c, T v)
{
    T c0 = _InterlockedCompareExchange((long*)&x), v, c);
    if (c0 == c)
    {
        return true;
    }
    else
    {
        c = c0;
        return false;
    }
}
#endif

struct thread_node
{
    rl::var<thread_node*>       next;
    rl::var<size_t>             count;
    rl::var<size_t>             unconsumed;
    rl::HANDLE                  sema;
    rl::CRITICAL_SECTION        mtx;
};


void on_thread_exit(thread_node*& t_thread_node)
{
    thread_node* head = t_thread_node;
    thread_node* my = 0;
    if (head)
    {
        rl::EnterCriticalSection(&head->mtx, $);
        std::atomic_thread_fence($)(std::memory_order_seq_cst);
        if (head->next($))
        {
            my = head->next($);
            head->next($) = (thread_node*)my->next($);
        }
        else
        {
            my = head;
        }
        std::atomic_thread_fence($)(std::memory_order_seq_cst);
        rl::LeaveCriticalSection(&head->mtx, $);

        while (my->unconsumed($))
        {
            rl::WaitForSingleObject(my->sema, rl::RL_INFINITE, $);
            my->unconsumed($) -= 1;
        }

        rl::DeleteCriticalSection(&my->mtx, $);
        rl::CloseHandle(my->sema, $);
        RL_DELETE(my);
    }

}

struct eventcount
{
    eventcount()
    {
        root($) = 0;
        rl::InitializeCriticalSection(&mtx, $);
    }

    ~eventcount()
    {
        rl::DeleteCriticalSection(&mtx, $);
    }

    void prepare_wait(thread_node*& t_thread_node)
    {
        thread_node* my = 0;
        thread_node* head = t_thread_node;
        if (head)
        {
            rl::EnterCriticalSection(&head->mtx, $);
            std::atomic_thread_fence($)(std::memory_order_seq_cst);
            RL_ASSERT (root($) != head);
            if (head->next($))
            {
                my = head->next($);
                head->next($) = (thread_node*)my->next($);
                my->next($) = 0;

                RL_ASSERT (0 == my->count($));
            }
            else
            {
                my = head;

                RL_ASSERT(0 == my->count($));
            }
            std::atomic_thread_fence($)(std::memory_order_seq_cst);
            rl::LeaveCriticalSection(&head->mtx, $);
        }
        else
        {
            my = RL_NEW thread_node;
            my->next($) = 0;
            my->count($) = 0;
            my->unconsumed($) = 0;
            my->sema = rl::CreateSemaphore(0, 0, LONG_MAX, 0, $);
            rl::InitializeCriticalSection(&my->mtx, $);
        }

        while (my->unconsumed($))
        {
            rl::WaitForSingleObject(my->sema, rl::RL_INFINITE, $);
            my->unconsumed($) -= 1;
        }

        RL_ASSERT(0 == my->next($));
        RL_ASSERT(0 == my->count($));

        rl::EnterCriticalSection(&mtx, $);
        std::atomic_thread_fence($)(std::memory_order_seq_cst);
        RL_ASSERT(root($) != my);
        if (root($))
        {
            my->next($) = (thread_node*)((thread_node*)root($))->next($);
            ((thread_node*)root($))->next($) = my;

            my = root($);
        }
        else
        {
            root($) = my;

        }
        ((thread_node*)root($))->count($) += 1;
        std::atomic_thread_fence($)(std::memory_order_seq_cst);
        rl::LeaveCriticalSection(&mtx, $);
        t_thread_node = my;
    }

    void wait(thread_node*& t_thread_node)
    {
        thread_node* head = t_thread_node;
        if (head == root($))
        {
            rl::WaitForSingleObject(head->sema, rl::RL_INFINITE, $);
        }
        else
        {
            rl::EnterCriticalSection(&head->mtx, $);
            std::atomic_thread_fence($)(std::memory_order_seq_cst);
            head->unconsumed($) += 1;
            std::atomic_thread_fence($)(std::memory_order_seq_cst);
            rl::LeaveCriticalSection(&head->mtx, $);
        }
    }

    void retire_wait(thread_node*& t_thread_node)
    {
        thread_node* head = t_thread_node;
        if (head == root($))
        {
            rl::EnterCriticalSection(&mtx, $);
            std::atomic_thread_fence($)(std::memory_order_seq_cst);
            if (head == root($))
            {
                thread_node* my = 0;
                head->count($) -= 1;
                if (head->next($))
                {
                    my = head->next($);
                    head->next($) = (thread_node*)my->next($);
                    my->next($) = 0;
                }
                else
                {
                    my = head;
                    root($) = 0;
                }
                std::atomic_thread_fence($)(std::memory_order_seq_cst);
                rl::LeaveCriticalSection(&mtx, $);
                t_thread_node = my;
                return;
            }
            std::atomic_thread_fence($)(std::memory_order_seq_cst);
            rl::LeaveCriticalSection(&mtx, $);
        }
        rl::EnterCriticalSection(&head->mtx, $);
        std::atomic_thread_fence($)(std::memory_order_seq_cst);
        head->unconsumed($) += 1;
        std::atomic_thread_fence($)(std::memory_order_seq_cst);
        rl::LeaveCriticalSection(&head->mtx, $);
    }

    void signal_all()
    {
        thread_node* head = root($);
        if (0 == head)
            return;
        rl::EnterCriticalSection(&mtx, $);
        std::atomic_thread_fence($)(std::memory_order_seq_cst);
        if (head != root($))
        {
            std::atomic_thread_fence($)(std::memory_order_seq_cst);
            rl::LeaveCriticalSection(&mtx, $);
            return;
        }
        size_t count = head->count($);
        head->count($) = 0;
        root($) = 0;
        std::atomic_thread_fence($)(std::memory_order_seq_cst);
        rl::LeaveCriticalSection(&mtx, $);
        rl::ReleaseSemaphore(head->sema, count, 0, $);
    }

    std::atomic<thread_node*>       root;
    rl::CRITICAL_SECTION            mtx;

}; 




struct test_ec : rl::test_suite<test_ec, 8>
{
    std::atomic<int> x [2];
    eventcount ec;

    void before()
    {
        x[0]($) = 0;
        x[1]($) = 0;
    }

    void thread(unsigned idx)
    {
        if (idx < 4)
        {
            for (int i = 0; i != 3; ++i)
            {
                x[idx % 2]($).fetch_add(1);
                ec.signal_all();
            }
        }
        else
        {
            thread_node* my = 0;
            for (int i = 0; i != 3; ++i)
            {
                for (;;)
                {
                    int cmp = x[idx % 2]($);
                    if (cmp > 0)
                    {
                        if (x[idx % 2]($).compare_exchange(cmp, cmp - 1))
                            break;
                    }
                    else
                    {
                        for (;;)
                        {
                            ec.prepare_wait(my);
                            cmp = x[idx % 2]($);
                            if (cmp > 0)
                            {
                                ec.retire_wait(my);
                                break;
                            }
                            ec.wait(my);
                            cmp = x[idx % 2]($);
                            if (cmp > 0)
                            {
                                break;
                            }
                        }
                    }
                }
            }
            on_thread_exit(my);
        }
    }
};



int main()
{
    rl::test_params p;
    p.iteration_count = 20000000;
    p.initial_state = "10000000";
    rl::simulate<test_ec>(p);
}

