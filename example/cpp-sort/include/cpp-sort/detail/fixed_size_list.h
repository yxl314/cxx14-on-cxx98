#ifndef CPPSORT_DETAIL_FIXED_SIZE_LIST_H_
#define CPPSORT_DETAIL_FIXED_SIZE_LIST_H_

#include <cstddef>
#include <iterator>
#include <memory>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include "attributes.h"
#include "config.h"
#include "memory.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{

    struct list_node_base
    {
        explicit list_node_base(list_node_base* next) noexcept:
            next(next)
        {}

        list_node_base(list_node_base* prev, list_node_base* next) noexcept:
            prev(prev),
            next(next)
        {}

        list_node_base(const list_node_base&) = delete;
        list_node_base(list_node_base&&) = delete;
        list_node_base& operator=(const list_node_base&) = delete;
        list_node_base& operator=(list_node_base&&) = delete;

        list_node_base* prev;
        list_node_base* next;
    };

    template<typename T>
    struct list_node:
        list_node_base
    {
        using value_type = T;

        using list_node_base::list_node_base;

        explicit list_node(list_node_base* next) noexcept:
            list_node_base(next)
        {}

        list_node(list_node_base* prev, list_node_base* next) noexcept:
            list_node_base(prev, next)
        {}

        ~list_node() {}

        union { T value; };
    };

    template<typename Result, typename NodeType, Result NodeType::* Ptr>
    auto destroy_node_contents(NodeType* node)
        -> void
    {
        detail::destroy_at(&(node->*Ptr));
    }

    template<typename NodeType>
    struct fixed_size_list_node_pool
    {
        public:

            using node_type = NodeType;

            fixed_size_list_node_pool(const fixed_size_list_node_pool&) = delete;
            fixed_size_list_node_pool(fixed_size_list_node_pool&&) = delete;
            fixed_size_list_node_pool& operator=(const fixed_size_list_node_pool&) = delete;
            fixed_size_list_node_pool& operator=(fixed_size_list_node_pool&&) = delete;

            explicit fixed_size_list_node_pool(std::ptrdiff_t capacity):
                buffer_(static_cast<node_type*>(::operator new(capacity * sizeof(node_type))),
                       operator_deleter(capacity * sizeof(node_type))),
                first_free_(buffer_.get()),
                capacity_(capacity)
            {
                CPPSORT_ASSERT(capacity > 0);

                auto ptr = buffer_.get();
                for (std::ptrdiff_t n = 0 ; n < capacity - 1 ; ++n, ++ptr) {
                    ::new (ptr) node_type(ptr + 1);
                }
                ::new (ptr) node_type(nullptr);
            }

            ~fixed_size_list_node_pool()
            {
                node_type* ptr = buffer_.get();
                for (std::ptrdiff_t n = 0 ; n < capacity_ ; ++n, ++ptr) {
                    detail::destroy_at(ptr);
                }
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto next_free_node() noexcept
                -> node_type*
            {
                CPPSORT_ASSERT(first_free_ != nullptr);
                auto new_node = first_free_;
                first_free_ = first_free_->next;
                return static_cast<node_type*>(new_node);
            }

            auto retrieve_nodes(list_node_base* first, list_node_base* last) noexcept
                -> void
            {
                last->next = first_free_;
                first_free_ = first;
            }

            auto reset_nodes(std::ptrdiff_t until_n) noexcept
                -> void
            {
                auto ptr = buffer_.get();
                for (std::ptrdiff_t n = 0; n < until_n - 1; ++n, ++ptr) {
                    ptr->next = ptr + 1;
                }
                if (until_n == capacity_) {
                    ptr->next = nullptr;
                } else {
                    ptr->next = ptr + 1;
                }
                first_free_ = buffer_.get();
            }

        private:

            cxx14::unique_ptr<node_type, operator_deleter> buffer_;

            list_node_base* first_free_;

            std::ptrdiff_t capacity_;
    };

    template<typename NodeType>
    struct fixed_size_list_iterator
    {
        public:

            using node_type         = NodeType;
            using iterator_category = cxx14::bidirectional_iterator_tag;
            using value_type        = typename node_type::value_type;
            using difference_type   = std::ptrdiff_t;
            using pointer           = value_type*;
            using reference         = value_type&;

            fixed_size_list_iterator() = default;

            constexpr explicit fixed_size_list_iterator(list_node_base* ptr) noexcept:
                ptr_(ptr)
            {}

            constexpr explicit fixed_size_list_iterator(NodeType* ptr) noexcept:
                ptr_(ptr)
            {}

            CPPSORT_ATTRIBUTE_NODISCARD
            constexpr auto base() const noexcept
                -> node_type*
            {
                return static_cast<node_type*>(ptr_);
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto operator*() const noexcept
                -> reference
            {
                return static_cast<node_type*>(ptr_)->value;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto operator->() const noexcept
                -> pointer
            {
                return &(operator*());
            }

            auto operator++() noexcept
                -> fixed_size_list_iterator&
            {
                ptr_ = ptr_->next;
                return *this;
            }

            auto operator++(int) noexcept
                -> fixed_size_list_iterator
            {
                auto tmp = *this;
                operator++();
                return tmp;
            }

            auto operator--() noexcept
                -> fixed_size_list_iterator&
            {
                ptr_ = ptr_->prev;
                return *this;
            }

            auto operator--(int) noexcept
                -> fixed_size_list_iterator
            {
                auto tmp = *this;
                operator--();
                return tmp;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend constexpr auto operator==(const fixed_size_list_iterator& lhs, const fixed_size_list_iterator& rhs) noexcept
                -> bool
            {
                return lhs.base() == rhs.base();
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            friend constexpr auto operator!=(const fixed_size_list_iterator& lhs, const fixed_size_list_iterator& rhs) noexcept
                -> bool
            {
                return lhs.base() != rhs.base();
            }

        private:

            list_node_base* ptr_ = nullptr;
    };

    template<typename NodeType>
    struct fixed_size_list
    {
        public:

            using node_type = NodeType;
            using node_value_destructor_t = void(*)(node_type*);

            using value_type = typename node_type::value_type;
            using size_type = std::size_t;
            using reference = value_type&;
            using const_reference = const value_type&;
            using pointer = value_type*;
            using const_pointer = const value_type*;
            using difference_type = std::ptrdiff_t;
            using iterator = fixed_size_list_iterator<node_type>;

            fixed_size_list(const fixed_size_list&) = delete;
            fixed_size_list& operator=(const fixed_size_list&) = delete;

            explicit constexpr fixed_size_list(fixed_size_list_node_pool<node_type>& node_pool) noexcept:
                node_pool_(&node_pool),
                sentinel_node_(&sentinel_node_, &sentinel_node_),
                node_destructor_(destroy_node_contents<value_type, node_type, &node_type::value>)
            {}

            constexpr fixed_size_list(fixed_size_list_node_pool<node_type>& node_pool,
                                      node_value_destructor_t node_destructor) noexcept:
                node_pool_(&node_pool),
                sentinel_node_(&sentinel_node_, &sentinel_node_),
                node_destructor_(node_destructor)
            {}

            constexpr fixed_size_list(fixed_size_list&& other) noexcept:
                node_pool_(other.node_pool_),
                sentinel_node_(cxx14::exchange(other.sentinel_node_.prev, &other.sentinel_node_),
                               cxx14::exchange(other.sentinel_node_.next, &other.sentinel_node_)),
                node_destructor_(other.node_destructor_)
            {
                if (sentinel_node_.prev == &other.sentinel_node_) {
                    sentinel_node_.prev = &sentinel_node_;
                } else {
                    sentinel_node_.prev->next = &sentinel_node_;
                }
                if (sentinel_node_.next == &other.sentinel_node_) {
                    sentinel_node_.next = &sentinel_node_;
                } else {
                    sentinel_node_.next->prev = &sentinel_node_;
                }
            }

            auto operator=(fixed_size_list&& other) noexcept
                -> fixed_size_list&
            {
                node_pool_ = other.node_pool_;
                if (other.sentinel_node_.prev != &other.sentinel_node_) {
                    sentinel_node_.prev = cxx14::exchange(other.sentinel_node_.prev, &other.sentinel_node_);
                    sentinel_node_.prev->next = &sentinel_node_;
                } else {
                    sentinel_node_.prev = &sentinel_node_;
                }
                if (other.sentinel_node_.next != &other.sentinel_node_) {
                    sentinel_node_.next = cxx14::exchange(other.sentinel_node_.next, &other.sentinel_node_);
                    sentinel_node_.next->prev = &sentinel_node_;
                } else {
                    sentinel_node_.next = &sentinel_node_;
                }
                return *this;
            }

            fixed_size_list(const cxx14::tag<fixed_size_list>& other) noexcept:
                fixed_size_list(static_cast<fixed_size_list&&>(other.get()))
            {}

            auto operator=(const cxx14::tag<fixed_size_list>& other) noexcept
                -> fixed_size_list&
            {
                return *this = static_cast<fixed_size_list&&>(other.get());
            }

            ~fixed_size_list()
            {
                auto ptr = sentinel_node_.next;
                if (ptr != &sentinel_node_) {
                    do {
                        auto next_ptr = ptr->next;
                        node_destructor_(static_cast<node_type*>(ptr));
                        ptr = next_ptr;
                    } while (ptr != &sentinel_node_);

                    node_pool_->retrieve_nodes(sentinel_node_.next, sentinel_node_.prev);
                }
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto front() noexcept
                -> reference
            {
                return static_cast<node_type*>(sentinel_node_.next)->value;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto back() noexcept
                -> reference
            {
                return static_cast<node_type*>(sentinel_node_.prev)->value;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto node_pool() noexcept
                -> fixed_size_list_node_pool<node_type>&
            {
                return *node_pool_;
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto begin() noexcept
                -> iterator
            {
                return iterator(sentinel_node_.next);
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto end() noexcept
                -> iterator
            {
                return iterator(&sentinel_node_);
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto is_empty() const noexcept
                -> bool
            {
                return &sentinel_node_ == sentinel_node_.next;
            }

            auto insert(iterator pos, const value_type& value)
                -> iterator
            {
                return iterator(insert_node_(pos.base(), value));
            }

            auto insert(iterator pos, value_type&& value)
                -> iterator
            {
                return iterator(insert_node_(pos.base(), static_cast<typename std::remove_reference<decltype((value))>::type&&>(value)));
            }

            auto push_back(const value_type& value)
                -> void
            {
                insert_node_(&sentinel_node_, value);
            }

            auto push_back(value_type&& value)
                -> void
            {
                insert_node_(&sentinel_node_, static_cast<typename std::remove_reference<decltype((value))>::type&&>(value));
            }

            template<typename Callable>
            auto push_back(Callable&& setter)
                -> void
            {
                insert_node_(&sentinel_node_, static_cast<Callable&&>(setter));
            }

            auto push_front(const value_type& value)
                -> void
            {
                insert_node_(sentinel_node_.next, value);
            }

            auto push_front(value_type&& value)
                -> void
            {
                insert_node_(sentinel_node_.next, static_cast<typename std::remove_reference<decltype((value))>::type&&>(value));
            }

            template<typename Callable>
            auto push_front(Callable&& setter)
                -> void
            {
                insert_node_(sentinel_node_.next, static_cast<Callable&&>(setter));
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto extract(list_node_base* node) noexcept
                -> node_type*
            {
                CPPSORT_ASSERT(node != &sentinel_node_);
                CPPSORT_ASSERT(not is_empty());
                node->prev->next = node->next;
                node->next->prev = node->prev;
                return static_cast<node_type*>(node);
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto extract(iterator pos) noexcept
                -> node_type*
            {
                return extract(pos.base());
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto extract_back() noexcept
                -> node_type*
            {
                return extract(sentinel_node_.prev);
            }

            CPPSORT_ATTRIBUTE_NODISCARD
            auto extract_front() noexcept
                -> node_type*
            {
                return extract(sentinel_node_.next);
            }

            auto set_node_destructor(node_value_destructor_t node_destructor) noexcept
                -> void
            {
                node_destructor_ = static_cast<typename std::remove_reference<decltype((node_destructor))>::type&&>(node_destructor);
            }

            template<typename Compare, typename Projection>
            auto merge(fixed_size_list& other, Compare compare, Projection projection)
                -> void
            {
                merge(begin(), end(), other, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            template<typename Compare, typename Projection>
            auto merge(iterator first, iterator last, fixed_size_list& other,
                       Compare compare, Projection projection)
                -> void
            {
                auto&& comp = utility::as_function(compare);
                auto&& proj = utility::as_function(projection);

                if (first == last) {
                    splice(last, other);
                    return;
                }
                if (other.is_empty()) {
                    return;
                }

                auto other_it = other.begin();
                auto other_end = other.end();

                do {
                    if (comp(proj(*other_it), proj(*first))) {
                        auto insert_begin = other_it;
                        do {
                            ++other_it;
                        } while (other_it != other_end && comp(proj(*other_it), proj(*first)));
                        fast_splice_(first, insert_begin, other_it);
                    } else {
                        ++first;
                    }

                    if (first == last) {
                        fast_splice_(last, other_it, other_end);
                        other.sentinel_node_.next = &other.sentinel_node_;
                        other.sentinel_node_.prev = &other.sentinel_node_;
                        return;
                    }
                } while (other_it != other_end);

                other.sentinel_node_.next = &other.sentinel_node_;
                other.sentinel_node_.prev = &other.sentinel_node_;
            }

            template<typename Compare, typename Projection>
            auto merge_unsafe(fixed_size_list& other, Compare compare, Projection projection)
                -> void
            {
                merge_unsafe(begin(), end(), other, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            template<typename Compare, typename Projection>
            auto merge_unsafe(iterator first, iterator last, fixed_size_list& other,
                              Compare compare, Projection projection)
                -> void
            {

                auto&& comp = utility::as_function(compare);
                auto&& proj = utility::as_function(projection);

                if (is_empty()) {
                    splice(last, other);
                    return;
                }
                if (other.is_empty()) {
                    return;
                }

                auto other_it = other.begin();
                auto other_end = other.end();

                while (other_it != other_end) {
                    if (comp(proj(*other_it), proj(*first))) {
                        iterator insert_first = other_it;
                        iterator insert_last;
                        do {
                            insert_last = other_it;
                            ++other_it;
                        } while (other_it != other_end && comp(proj(*other_it), proj(*first)));
                        first.base()->prev->next = insert_first.base();
                        insert_last.base()->next = first.base();
                    } else {
                        ++first;
                    }

                    if (first == last) {
                        last.base()->prev->next = other_it.base();
                        other_end.base()->prev->next = last.base();
                        other.sentinel_node_.next = &other.sentinel_node_;
                        other.sentinel_node_.prev = &other.sentinel_node_;
                        return;
                    }
                }

                other.sentinel_node_.next = &other.sentinel_node_;
                other.sentinel_node_.prev = &other.sentinel_node_;
            }

            auto splice(iterator pos, fixed_size_list& other) noexcept
                -> void
            {
                if (other.is_empty()) {
                    return;
                }
                splice(pos, other, other.begin(), other.end());
            }

            auto splice(iterator pos, fixed_size_list&, iterator first, iterator last) noexcept
                -> void
            {
                CPPSORT_ASSERT(first.base() != last.base());

                auto last_1 = last.base()->prev;

                first.base()->prev->next = last.base();
                last.base()->prev = first.base()->prev;

                pos.base()->prev->next = first.base();
                first.base()->prev = pos.base()->prev;
                pos.base()->prev = last_1;
                last_1->next = pos.base();
            }

        private:

            auto insert_node_(list_node_base* pos, const cxx14::tag<value_type>& tag)
                -> node_type*
            {
                node_type* new_node = node_pool_->next_free_node();
                construct_node_value_(new_node, tag,
                    cxx14::integral_constant<bool,
                        cxx14::move_detail::has_tag_ctor<value_type>::value>{});
                link_node_before_(new_node, pos);
                return new_node;
            }

            auto push_back(const cxx14::tag<value_type>& tag)
                -> void
            {
                insert_node_(&sentinel_node_, tag);
            }

            auto push_front(const cxx14::tag<value_type>& tag)
                -> void
            {
                insert_node_(sentinel_node_.next, tag);
            }

            static void construct_node_value_(node_type* node,
                                              const cxx14::tag<value_type>& tag,
                                              cxx14::true_type)
            {
                ::new (&node->value) value_type(tag);
            }

            static void construct_node_value_(node_type* node,
                                              const cxx14::tag<value_type>& tag,
                                              cxx14::false_type)
            {
                ::new (&node->value) value_type(tag.get());
            }

            auto insert_node_(list_node_base* pos, const value_type& value)
                -> node_type*
            {
                node_type* new_node = node_pool_->next_free_node();
                ::new (&new_node->value) value_type(value);
                link_node_before_(new_node, pos);
                return new_node;
            }

            auto insert_node_(list_node_base* pos, value_type&& value)
                -> node_type*
            {
                node_type* new_node = node_pool_->next_free_node();
                ::new (&new_node->value) value_type(static_cast<typename std::remove_reference<decltype((value))>::type&&>(value));
                link_node_before_(new_node, pos);
                return new_node;
            }

            template<typename Callable>
            auto insert_node_(list_node_base* pos, Callable setter)
                -> node_type*
            {
                node_type* new_node = node_pool_->next_free_node();
                setter(new_node);
                link_node_before_(new_node, pos);
                return new_node;
            }

            auto link_node_before_(list_node_base* node, list_node_base* pos) noexcept
                -> void
            {
                node->prev = pos->prev;
                node->next = pos;
                node->prev->next = node;
                node->next->prev = node;
            }

            auto fast_splice_(iterator pos, iterator first, iterator last) noexcept
                -> void
            {
                CPPSORT_ASSERT(first.base() != last.base());

                pos.base()->prev->next = first.base();
                first.base()->prev = pos.base()->prev;
                pos.base()->prev = last.base()->prev;
                last.base()->prev->next = pos.base();
            }

            fixed_size_list_node_pool<node_type>* node_pool_;

            list_node_base sentinel_node_;

            node_value_destructor_t node_destructor_;
    };
}}

#endif
