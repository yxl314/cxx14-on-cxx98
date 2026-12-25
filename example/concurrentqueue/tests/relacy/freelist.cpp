#include "relacy/relacy/relacy_std.hpp"


template <typename N>
struct FreeListNode
{
    FreeListNode() : freeListRefs(0), freeListNext(nullptr) { }

    std::atomic<std::uint32_t> freeListRefs;
    std::atomic<N*> freeListNext;
};

template<typename N>
struct FreeList
{
    FreeList() : freeListHead(nullptr) { }

    inline void add(N* node)
    {
        if (node->freeListRefs.fetch_add(SHOULD_BE_ON_FREELIST, std::memory_order_acq_rel) == 0) {
     	   add_knowing_refcount_is_zero(node);
        }
    }

    inline N* try_get()
    {
        auto head = freeListHead.load(std::memory_order_acquire);
        while (head != nullptr) {
            auto prevHead = head;
            auto refs = head->freeListRefs.load(std::memory_order_relaxed);
            if ((refs & REFS_MASK) == 0 || !head->freeListRefs.compare_exchange_strong(refs, refs + 1,
                    std::memory_order_acquire, std::memory_order_relaxed)) {
                head = freeListHead.load(std::memory_order_acquire);
                continue;
            }

            auto next = head->freeListNext.load(std::memory_order_relaxed);
            if (freeListHead.compare_exchange_strong(head, next,
                    std::memory_order_acquire, std::memory_order_relaxed)) {
                RL_ASSERT((head->freeListRefs.load(std::memory_order_relaxed) & SHOULD_BE_ON_FREELIST) == 0);

                head->freeListRefs.fetch_add(-2, std::memory_order_release);

                return head;
            }

            refs = prevHead->freeListRefs.fetch_add(-1, std::memory_order_acq_rel);
            if (refs == SHOULD_BE_ON_FREELIST + 1) {
                add_knowing_refcount_is_zero(prevHead);
            }
        }

        return nullptr;
    }

    N* head_unsafe() const { return freeListHead.load(std::memory_order_relaxed); }

private:
    inline void add_knowing_refcount_is_zero(N* node)
    {
        auto head = freeListHead.load(std::memory_order_relaxed);
        while (true) {
            node->freeListNext.store(head, std::memory_order_relaxed);
            node->freeListRefs.store(1, std::memory_order_release);
            if (!freeListHead.compare_exchange_strong(head, node,
                    std::memory_order_release, std::memory_order_relaxed)) {
                if (node->freeListRefs.fetch_add(SHOULD_BE_ON_FREELIST - 1, std::memory_order_release) == 1) {
                    continue;
                }
            }
            return;
        }
    }

private:
	static const std::uint32_t REFS_MASK = 0x7FFFFFFF;
	static const std::uint32_t SHOULD_BE_ON_FREELIST = 0x80000000;
	
    std::atomic<N*> freeListHead;
};


struct TestNode : FreeListNode<TestNode>
{
	int value;
	TestNode() { }
	explicit TestNode(int value) : value(value) { }
};

struct basic_test : rl::test_suite<basic_test, 2>
{
	FreeList<TestNode> freeList;
	TestNode initialNodes[2];
	
	void before()
	{
	}
	
	void thread(unsigned int tid)
	{
		TestNode* node = &initialNodes[tid];
		node->value = tid;
		freeList.add(node);
		
		node = freeList.try_get();
		if (node != nullptr) {
			freeList.add(node);
		}
	}
	
	void after()
	{
	}
	
	void invariant()
	{
	}
};

struct full_test : rl::test_suite<full_test, 4>
{
    FreeList<TestNode> freeList;
    TestNode initialNodes[6];
    
    void before()
    {
    }
    
    void thread(unsigned int tid)
    {
        TestNode* node;
        int myNodeCount = tid >= 4 ? 2 : 1;
        for (int i = 0; i != myNodeCount; ++i) {
            node = &initialNodes[tid + (tid >= 5 ? 1 : 0) + i];
            node->value = tid;
            freeList.add(node);
        }
        
        for (int i = 0; i != 3; ++i) {
            node = freeList.try_get();
            if (node != nullptr) {
                freeList.add(node);
            }
        }
    }
    
    void after()
    {
    }
    
    void invariant()
    {
    }
};

int main()
{
	rl::test_params params;
	params.search_type = rl::sched_random;
	params.iteration_count = 1000000;
    rl::simulate<basic_test>(params);
	rl::simulate<full_test>(params);
	
	return 0;
}
