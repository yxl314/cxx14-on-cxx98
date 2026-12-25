#ifndef __TBB__flow_graph_tagged_buffer_impl_H
#define __TBB__flow_graph_tagged_buffer_impl_H

#ifndef __TBB_flow_graph_H
#error Do not #include this internal file directly; use public TBB headers instead.
#endif

template<typename T, typename U, size_t NoTagMark>
struct otherData {
    T t;
    U next;
    otherData() : t(NoTagMark), next(NULL) {}
};

template<typename TagType, typename ValueType, size_t NoTagMark>
struct buffer_element_type {
    typedef typename aligned_pair<ValueType, otherData<TagType, void *, NoTagMark> >::type type;
};

template
    <
     typename TagType, 
     typename ValueType, 
     size_t   NoTagMark = 0,
     typename Allocator=tbb::cache_aligned_allocator< typename buffer_element_type<TagType, ValueType, NoTagMark>::type >
    >
class tagged_buffer {
public:
    static const size_t INITIAL_SIZE = 8;
    static const TagType NO_TAG = TagType(NoTagMark);
    typedef ValueType value_type;
    typedef typename buffer_element_type<TagType, ValueType, NO_TAG>::type element_type;
    typedef value_type *pointer_type;
    typedef element_type *list_array_type;
    typedef list_array_type *pointer_array_type;
    typedef typename Allocator::template rebind<list_array_type>::other pointer_array_allocator_type;
    typedef typename Allocator::template rebind<element_type>::other elements_array_allocator;
private:
    size_t my_size;
    size_t nelements;
    pointer_array_type pointer_array;
    list_array_type elements_array;
    element_type* free_list;

    size_t mask() { return my_size - 1; }

    static size_t hash(TagType t) {
        return uintptr_t(t)*tbb::internal::select_size_t_constant<0x9E3779B9,0x9E3779B97F4A7C15ULL>::value;
    }

    void set_up_free_list( element_type **p_free_list, list_array_type la, size_t sz) {
        for(size_t i=0; i < sz - 1; ++i ) {
            la[i].second.next = &(la[i+1]);
            la[i].second.t = NO_TAG;
        }
        la[sz-1].second.next = NULL;
        *p_free_list = &(la[0]);
    }

    struct DoCleanup {
        pointer_array_type *my_pa;
        list_array_type *my_elements;
        size_t my_size;

        DoCleanup(pointer_array_type &pa, list_array_type &my_els, size_t sz) :
            my_pa(&pa), my_elements(&my_els), my_size(sz) {  }
        ~DoCleanup() {
            if(my_pa) {
                size_t dont_care = 0;
                internal_free_buffer(*my_pa, *my_elements, my_size, dont_care);
            }
        }
    };

    void grow_array() {
        size_t new_size = my_size*2;
        size_t new_nelements = nelements;
        list_array_type new_elements_array = NULL;
        pointer_array_type new_pointer_array = NULL;
        list_array_type new_free_list = NULL;
        {
            DoCleanup my_cleanup(new_pointer_array, new_elements_array, new_size);
            new_elements_array = elements_array_allocator().allocate(my_size);
            new_pointer_array = pointer_array_allocator_type().allocate(new_size);
            for(size_t i=0; i < new_size; ++i) new_pointer_array[i] = NULL;
            set_up_free_list(&new_free_list, new_elements_array, my_size );

            for(size_t i=0; i < my_size; ++i) {
                for( element_type* op = pointer_array[i]; op; op = (element_type *)(op->second.next)) {
                    value_type *ov = reinterpret_cast<value_type *>(&(op->first));
                    internal_tagged_insert(new_pointer_array, new_size, new_free_list, op->second.t, *ov);
                }
            }
            my_cleanup.my_pa = NULL;
            my_cleanup.my_elements = NULL;
        }

        internal_free_buffer(pointer_array, elements_array, my_size, nelements);
        free_list = new_free_list;
        pointer_array = new_pointer_array;
        elements_array = new_elements_array;
        my_size = new_size;
        nelements = new_nelements;
    }

    void internal_tagged_insert( element_type **p_pointer_array, size_t p_sz, list_array_type &p_free_list,
            const TagType t, const value_type &v) {
        size_t l_mask = p_sz-1;
        size_t h = hash(t) & l_mask;
        __TBB_ASSERT(p_free_list, "Error: free list not set up.");
        element_type* my_elem = p_free_list; p_free_list = (element_type *)(p_free_list->second.next);
        my_elem->second.t = t;
        (void) new(&(my_elem->first)) value_type(v);
        my_elem->second.next = p_pointer_array[h];
        p_pointer_array[h] = my_elem;
    }

    void internal_initialize_buffer() {
        pointer_array = pointer_array_allocator_type().allocate(my_size);
        for(size_t i = 0; i < my_size; ++i) pointer_array[i] = NULL;
        elements_array = elements_array_allocator().allocate(my_size / 2);
        set_up_free_list(&free_list, elements_array, my_size / 2);
    }

    static void internal_free_buffer( pointer_array_type &pa, list_array_type &el, size_t &sz, size_t &ne ) {
        if(pa) {
            for(size_t i = 0; i < sz; ++i ) {
                element_type *p_next;
                for( element_type *p = pa[i]; p; p = p_next) {
                    p_next = (element_type *)p->second.next;
                    value_type *vp = reinterpret_cast<value_type *>(&(p->first));
                    vp->~value_type();
                }
            }
            pointer_array_allocator_type().deallocate(pa, sz); 
            pa = NULL;
        }
        if(el) {
            elements_array_allocator().deallocate(el, sz / 2);
            el = NULL;
        }
        sz = INITIAL_SIZE;
        ne = 0;
    }

public:
    tagged_buffer() : my_size(INITIAL_SIZE), nelements(0) {
        internal_initialize_buffer();
    }

    ~tagged_buffer() {
        internal_free_buffer(pointer_array, elements_array, my_size, nelements);
    }

    void reset() {
        internal_free_buffer(pointer_array, elements_array, my_size, nelements);
        internal_initialize_buffer();
    }

    bool tagged_insert(const TagType t, const value_type &v) {
        pointer_type p;
        if(tagged_find_ref(t, p)) {
            p->~value_type();
            (void) new(p) value_type(v);
            return false;
        }
        ++nelements;
        if(nelements*2 > my_size) grow_array();
        internal_tagged_insert(pointer_array, my_size, free_list, t, v);
        return true;
    }

    bool tagged_find_ref(const TagType t, pointer_type &v) {
        size_t i = hash(t) & mask();
        for(element_type* p = pointer_array[i]; p; p = (element_type *)(p->second.next)) {
            if(p->second.t == t) {
                v = reinterpret_cast<pointer_type>(&(p->first));
                return true;
            }
        }
        return false;
    }

    bool tagged_find( const TagType t, value_type &v) {
        value_type *p;
        if(tagged_find_ref(t, p)) {
            v = *p;
            return true;
        }
        else
            return false;
    }

    void tagged_delete(const TagType t) {
        size_t h = hash(t) & mask();
        element_type* prev = NULL;
        for(element_type* p = pointer_array[h]; p; prev = p, p = (element_type *)(p->second.next)) {
            if(p->second.t == t) {
                value_type *vp = reinterpret_cast<value_type *>(&(p->first));
                vp->~value_type();
                p->second.t = NO_TAG;
                if(prev) prev->second.next = p->second.next;
                else pointer_array[h] = (element_type *)(p->second.next);
                p->second.next = free_list;
                free_list = p;
                --nelements;
                return;
            }
        }
        __TBB_ASSERT(false, "tag not found for delete");
    }
};
#endif
