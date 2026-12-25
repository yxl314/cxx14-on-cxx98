#include "tbb/concurrent_hash_map.h"

namespace tbb {

namespace internal {
#if !TBB_NO_LEGACY
struct hash_map_segment_base {
    typedef spin_rw_mutex segment_mutex_t;
    typedef size_t hashcode_t;
    static const size_t n_segment_bits = 6;
    static const size_t max_physical_size = size_t(1)<<(8*sizeof(hashcode_t)-n_segment_bits);
    segment_mutex_t my_mutex;
    atomic<size_t> my_logical_size;
    size_t my_physical_size;
    bool __TBB_EXPORTED_METHOD internal_grow_predicate() const;
};

bool hash_map_segment_base::internal_grow_predicate() const {
    return my_logical_size >= my_physical_size && my_physical_size < max_physical_size;
}
#endif

}

}

