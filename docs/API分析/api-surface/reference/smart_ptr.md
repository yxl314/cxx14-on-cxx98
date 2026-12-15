# reference 公开面：smart_ptr

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class | std::auto_ptr |  |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:286 |
| class | std::bad_weak_ptr |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:68 |
| class_partial_specialization | std::default_delete |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:84 |
| class_partial_specialization | std::hash |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:641 |
| class_partial_specialization | std::hash |  | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1588 |
| class_partial_specialization | std::hash |  | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:760 |
| class_partial_specialization | std::less |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:434 |
| class_partial_specialization | std::less |  | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1295 |
| class_partial_specialization | std::owner_less |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:543 |
| class_partial_specialization | std::owner_less |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:549 |
| class_partial_specialization | std::owner_less |  | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1510 |
| class_partial_specialization | std::owner_less |  | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1515 |
| class_partial_specialization | std::unique_ptr |  | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:368 |
| class_template | std::auto_ptr |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:87 |
| class_template | std::auto_ptr_ref |  | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:48 |
| class_template | std::default_delete |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:54 |
| class_template | std::enable_shared_from_this |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:557 |
| class_template | std::owner_less |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:349 |
| class_template | std::shared_ptr |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:93 |
| class_template | std::unique_ptr |  | template<typename _Tp, typename _Dp = default_delete<_Tp>> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:116 |
| class_template | std::weak_ptr |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:470 |
| constructor | std::auto_ptr::auto_ptr<type-parameter-0-0> | auto_ptr(auto_ptr& __a) |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:112 |
| constructor | std::auto_ptr::auto_ptr<type-parameter-0-0> | auto_ptr(auto_ptr_ref<element_type> __ref) |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:260 |
| constructor | std::auto_ptr::auto_ptr<type-parameter-0-0> | auto_ptr(element_type* __p) | defaults=__p=0 |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:103 |
| constructor | std::auto_ptr_ref::auto_ptr_ref<_Tp1> | auto_ptr_ref(_Tp1* __p) |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:53 |
| constructor | std::default_delete::default_delete<_Tp> | default_delete() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:57 |
| constructor | std::default_delete::default_delete<type-parameter-0-0[]> | default_delete() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:88 |
| constructor | std::shared_ptr::shared_ptr<_Tp> | shared_ptr() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:104 |
| constructor | std::shared_ptr::shared_ptr<_Tp> | shared_ptr(const shared_ptr&) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:107 |
| constructor | std::shared_ptr::shared_ptr<_Tp> | shared_ptr(nullptr_t) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:269 |
| constructor | std::shared_ptr::shared_ptr<_Tp> | shared_ptr(shared_ptr&& __r) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:229 |
| constructor | std::unique_ptr::unique_ptr<_Tp, _Dp> | unique_ptr() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:158 |
| constructor | std::unique_ptr::unique_ptr<_Tp, _Dp> | unique_ptr(const unique_ptr&) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:359 |
| constructor | std::unique_ptr::unique_ptr<_Tp, _Dp> | unique_ptr(nullptr_t) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:204 |
| constructor | std::unique_ptr::unique_ptr<_Tp, _Dp> | unique_ptr(pointer __p) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:170 |
| constructor | std::unique_ptr::unique_ptr<_Tp, _Dp> | unique_ptr(pointer __p, typename conditional<is_reference<deleter_type>::value, deleter_type, const deleter_type&>::type __d) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:185 |
| constructor | std::unique_ptr::unique_ptr<_Tp, _Dp> | unique_ptr(pointer __p, typename remove_reference<deleter_type>::type&& __d) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:197 |
| constructor | std::unique_ptr::unique_ptr<_Tp, _Dp> | unique_ptr(unique_ptr&& __u) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:209 |
| constructor | std::unique_ptr::unique_ptr<type-parameter-0-0[], type-parameter-0-1> | unique_ptr() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:435 |
| constructor | std::unique_ptr::unique_ptr<type-parameter-0-0[], type-parameter-0-1> | unique_ptr(const unique_ptr&) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:637 |
| constructor | std::unique_ptr::unique_ptr<type-parameter-0-0[], type-parameter-0-1> | unique_ptr(nullptr_t) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:494 |
| constructor | std::unique_ptr::unique_ptr<type-parameter-0-0[], type-parameter-0-1> | unique_ptr(unique_ptr&& __u) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:490 |
| constructor | std::weak_ptr::weak_ptr<_Tp> | weak_ptr() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:477 |
| constructor | std::weak_ptr::weak_ptr<_Tp> | weak_ptr(const weak_ptr&) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:483 |
| constructor | std::weak_ptr::weak_ptr<_Tp> | weak_ptr(weak_ptr&&) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:489 |
| conversion_function | std::unique_ptr::operator bool | bool () const noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:321 |
| conversion_function | std::unique_ptr::operator bool | bool () const noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:581 |
| destructor | std::auto_ptr::~auto_ptr<type-parameter-0-0> | ~auto_ptr() |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:170 |
| destructor | std::bad_weak_ptr::~bad_weak_ptr | ~bad_weak_ptr() |  | virtual | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:73 |
| destructor | std::unique_ptr::~unique_ptr<_Tp, _Dp> | ~unique_ptr() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:235 |
| destructor | std::unique_ptr::~unique_ptr<type-parameter-0-0[], type-parameter-0-1> | ~unique_ptr() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:503 |
| function | std::operator== | bool (const __shared_count<_Lp> &, const __shared_count<_Lp> &) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:717 |
| function | std::operator== | bool (const __weak_count<_Lp> &, const __weak_count<_Lp> &) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:814 |
| function_template | std::allocate_shared | shared_ptr<_Tp1> (const _Alloc &, _Args &&...) | template<typename _Tp1, typename _Alloc, typename... _Args> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:324 |
| function_template | std::allocate_shared | shared_ptr<_Tp> (const _Alloc &, _Args &&...) | template<typename _Tp, typename _Alloc, typename... _Args> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:617 |
| function_template | std::atomic_compare_exchange_strong | bool (__shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp>) | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:294 |
| function_template | std::atomic_compare_exchange_strong | bool (shared_ptr<_Tp> *, shared_ptr<_Tp> *, shared_ptr<_Tp>) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:242 |
| function_template | std::atomic_compare_exchange_strong_explicit | bool (__shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp>, memory_order, memory_order) | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:272 |
| function_template | std::atomic_compare_exchange_strong_explicit | bool (shared_ptr<_Tp> *, shared_ptr<_Tp> *, shared_ptr<_Tp>, memory_order, memory_order) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:220 |
| function_template | std::atomic_compare_exchange_weak | bool (__shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp>) | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:316 |
| function_template | std::atomic_compare_exchange_weak | bool (shared_ptr<_Tp> *, shared_ptr<_Tp> *, shared_ptr<_Tp>) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:263 |
| function_template | std::atomic_compare_exchange_weak_explicit | bool (__shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp>, memory_order, memory_order) | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:304 |
| function_template | std::atomic_compare_exchange_weak_explicit | bool (shared_ptr<_Tp> *, shared_ptr<_Tp> *, shared_ptr<_Tp>, memory_order, memory_order) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:251 |
| function_template | std::atomic_exchange | __shared_ptr<_Tp, _Lp> (__shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp>) | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:200 |
| function_template | std::atomic_exchange | shared_ptr<_Tp> (shared_ptr<_Tp> *, shared_ptr<_Tp>) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:181 |
| function_template | std::atomic_exchange_explicit | __shared_ptr<_Tp, _Lp> (__shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp>, memory_order) | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:189 |
| function_template | std::atomic_exchange_explicit | shared_ptr<_Tp> (shared_ptr<_Tp> *, shared_ptr<_Tp>, memory_order) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:171 |
| function_template | std::atomic_is_lock_free | bool (const __shared_ptr<_Tp, _Lp> *) | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:71 |
| function_template | std::atomic_is_lock_free | bool (const shared_ptr<_Tp> *) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:82 |
| function_template | std::atomic_load | __shared_ptr<_Tp, _Lp> (const __shared_ptr<_Tp, _Lp> *) | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:119 |
| function_template | std::atomic_load | shared_ptr<_Tp> (const shared_ptr<_Tp> *) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:106 |
| function_template | std::atomic_load_explicit | __shared_ptr<_Tp, _Lp> (const __shared_ptr<_Tp, _Lp> *, memory_order) | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:111 |
| function_template | std::atomic_load_explicit | shared_ptr<_Tp> (const shared_ptr<_Tp> *, memory_order) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:98 |
| function_template | std::atomic_store | void (__shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp>) | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:158 |
| function_template | std::atomic_store | void (shared_ptr<_Tp> *, shared_ptr<_Tp>) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:143 |
| function_template | std::atomic_store_explicit | void (__shared_ptr<_Tp, _Lp> *, __shared_ptr<_Tp, _Lp>, memory_order) | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:148 |
| function_template | std::atomic_store_explicit | void (shared_ptr<_Tp> *, shared_ptr<_Tp>, memory_order) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_atomic.h:134 |
| function_template | std::auto_ptr::auto_ptr<type-parameter-0-0> | void (auto_ptr<_Tp1> &) throw() | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:125 |
| function_template | std::auto_ptr::operator auto_ptr<type-parameter-1-0> | auto_ptr<_Tp1> () throw() | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:279 |
| function_template | std::auto_ptr::operator auto_ptr_ref<type-parameter-1-0> | auto_ptr_ref<_Tp1> () throw() | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:275 |
| function_template | std::auto_ptr::operator= | auto_ptr<type-parameter-0-0> &(auto_ptr<_Tp1> &) throw() | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:154 |
| function_template | std::const_pointer_cast | __shared_ptr<_Tp, _Lp> (const __shared_ptr<_Tp1, _Lp> &) noexcept | template<typename _Tp, typename _Tp1, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1324 |
| function_template | std::const_pointer_cast | shared_ptr<_Tp> (const shared_ptr<_Tp1> &) noexcept | template<typename _Tp, typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:451 |
| function_template | std::default_delete::default_delete<_Tp> | void (const default_delete<_Up> &) noexcept | template<typename _Up, typename = typename enable_if<is_convertible<_Up*, _Tp*>::value>::type>; enable_if<is_convertible<_Up*, _Tp*>::value> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:66 |
| function_template | std::default_delete::default_delete<type-parameter-0-0[]> | void (const default_delete<_Up[]> &) noexcept | template<typename _Up, typename = typename enable_if<is_convertible<_Up(*)[], _Tp(*)[]>::value>::type>; enable_if<is_convertible<_Up(*)[], _Tp(*)[]>::value> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:101 |
| function_template | std::default_delete::operator() | typename enable_if<is_convertible<_Up (*)[], _Tp (*)[]>::value>::type (_Up *) const | template<typename _Up>; enable_if<is_convertible<_Up(*)[], _Tp(*)[]>::value> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:106 |
| function_template | std::dynamic_pointer_cast | __shared_ptr<_Tp, _Lp> (const __shared_ptr<_Tp1, _Lp> &) noexcept | template<typename _Tp, typename _Tp1, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1334 |
| function_template | std::dynamic_pointer_cast | shared_ptr<_Tp> (const shared_ptr<_Tp1> &) noexcept | template<typename _Tp, typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:456 |
| function_template | std::get_deleter | _Del *(const __shared_ptr<_Tp, _Lp> &) noexcept | template<typename _Del, typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:76 |
| function_template | std::get_deleter | _Del *(const __shared_ptr<_Tp1, _Lp1> &) noexcept | template<typename _Del, typename _Tp1, _Lock_policy _Lp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1176 |
| function_template | std::make_shared | shared_ptr<_Tp> (_Args &&...) | template<typename _Tp, typename... _Args> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:632 |
| function_template | std::make_unique | typename _MakeUniq<_Tp>::__array (size_t) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:796 |
| function_template | std::make_unique | typename _MakeUniq<_Tp>::__invalid_type (_Args &&...) | template<typename _Tp, typename... _Args> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:802 |
| function_template | std::make_unique | typename _MakeUniq<_Tp>::__single_object (_Args &&...) | template<typename _Tp, typename... _Args> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:790 |
| function_template | std::operator!= | bool (const __shared_ptr<_Tp, _Lp> &, nullptr_t) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1208 |
| function_template | std::operator!= | bool (const __shared_ptr<_Tp1, _Lp> &, const __shared_ptr<_Tp2, _Lp> &) noexcept | template<typename _Tp1, typename _Tp2, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1202 |
| function_template | std::operator!= | bool (const shared_ptr<_Tp1> &, const shared_ptr<_Tp2> &) noexcept | template<typename _Tp1, typename _Tp2> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:352 |
| function_template | std::operator!= | bool (const shared_ptr<_Tp> &, nullptr_t) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:358 |
| function_template | std::operator!= | bool (const unique_ptr<_Tp, _Dp> &, const unique_ptr<_Up, _Ep> &) | template<typename _Tp, typename _Dp, typename _Up, typename _Ep> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:667 |
| function_template | std::operator!= | bool (const unique_ptr<_Tp, _Dp> &, nullptr_t) noexcept | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:673 |
| function_template | std::operator!= | bool (nullptr_t, const __shared_ptr<_Tp, _Lp> &) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1213 |
| function_template | std::operator!= | bool (nullptr_t, const shared_ptr<_Tp> &) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:363 |
| function_template | std::operator!= | bool (nullptr_t, const unique_ptr<_Tp, _Dp> &) noexcept | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:678 |
| function_template | std::operator< | bool (const __shared_ptr<_Tp, _Lp> &, nullptr_t) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1227 |
| function_template | std::operator< | bool (const __shared_ptr<_Tp1, _Lp> &, const __shared_ptr<_Tp2, _Lp> &) noexcept | template<typename _Tp1, typename _Tp2, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1218 |
| function_template | std::operator< | bool (const shared_ptr<_Tp1> &, const shared_ptr<_Tp2> &) noexcept | template<typename _Tp1, typename _Tp2> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:368 |
| function_template | std::operator< | bool (const shared_ptr<_Tp> &, nullptr_t) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:377 |
| function_template | std::operator< | bool (const unique_ptr<_Tp, _Dp> &, const unique_ptr<_Up, _Ep> &) | template<typename _Tp, typename _Dp, typename _Up, typename _Ep> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:684 |
| function_template | std::operator< | bool (const unique_ptr<_Tp, _Dp> &, nullptr_t) | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:695 |
| function_template | std::operator< | bool (nullptr_t, const __shared_ptr<_Tp, _Lp> &) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1232 |
| function_template | std::operator< | bool (nullptr_t, const shared_ptr<_Tp> &) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:382 |
| function_template | std::operator< | bool (nullptr_t, const unique_ptr<_Tp, _Dp> &) | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:701 |
| function_template | std::operator<< | std::basic_ostream<_Ch, _Tr> &(std::basic_ostream<_Ch, _Tr> &, const __shared_ptr<_Tp, _Lp> &) | template<typename _Ch, typename _Tr, typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:66 |
| function_template | std::operator<= | bool (const __shared_ptr<_Tp, _Lp> &, nullptr_t) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1243 |
| function_template | std::operator<= | bool (const __shared_ptr<_Tp1, _Lp> &, const __shared_ptr<_Tp2, _Lp> &) noexcept | template<typename _Tp1, typename _Tp2, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1237 |
| function_template | std::operator<= | bool (const shared_ptr<_Tp1> &, const shared_ptr<_Tp2> &) noexcept | template<typename _Tp1, typename _Tp2> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:387 |
| function_template | std::operator<= | bool (const shared_ptr<_Tp> &, nullptr_t) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:393 |
| function_template | std::operator<= | bool (const unique_ptr<_Tp, _Dp> &, const unique_ptr<_Up, _Ep> &) | template<typename _Tp, typename _Dp, typename _Up, typename _Ep> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:708 |
| function_template | std::operator<= | bool (const unique_ptr<_Tp, _Dp> &, nullptr_t) | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:714 |
| function_template | std::operator<= | bool (nullptr_t, const __shared_ptr<_Tp, _Lp> &) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1248 |
| function_template | std::operator<= | bool (nullptr_t, const shared_ptr<_Tp> &) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:398 |
| function_template | std::operator<= | bool (nullptr_t, const unique_ptr<_Tp, _Dp> &) | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:719 |
| function_template | std::operator== | bool (const __shared_ptr<_Tp, _Lp> &, nullptr_t) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1192 |
| function_template | std::operator== | bool (const __shared_ptr<_Tp1, _Lp> &, const __shared_ptr<_Tp2, _Lp> &) noexcept | template<typename _Tp1, typename _Tp2, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1186 |
| function_template | std::operator== | bool (const shared_ptr<_Tp1> &, const shared_ptr<_Tp2> &) noexcept | template<typename _Tp1, typename _Tp2> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:336 |
| function_template | std::operator== | bool (const shared_ptr<_Tp> &, nullptr_t) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:342 |
| function_template | std::operator== | bool (const unique_ptr<_Tp, _Dp> &, const unique_ptr<_Up, _Ep> &) | template<typename _Tp, typename _Dp, typename _Up, typename _Ep> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:650 |
| function_template | std::operator== | bool (const unique_ptr<_Tp, _Dp> &, nullptr_t) noexcept | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:656 |
| function_template | std::operator== | bool (nullptr_t, const __shared_ptr<_Tp, _Lp> &) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1197 |
| function_template | std::operator== | bool (nullptr_t, const shared_ptr<_Tp> &) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:347 |
| function_template | std::operator== | bool (nullptr_t, const unique_ptr<_Tp, _Dp> &) noexcept | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:661 |
| function_template | std::operator> | bool (const __shared_ptr<_Tp, _Lp> &, nullptr_t) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1259 |
| function_template | std::operator> | bool (const __shared_ptr<_Tp1, _Lp> &, const __shared_ptr<_Tp2, _Lp> &) noexcept | template<typename _Tp1, typename _Tp2, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1253 |
| function_template | std::operator> | bool (const shared_ptr<_Tp1> &, const shared_ptr<_Tp2> &) noexcept | template<typename _Tp1, typename _Tp2> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:403 |
| function_template | std::operator> | bool (const shared_ptr<_Tp> &, nullptr_t) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:409 |
| function_template | std::operator> | bool (const unique_ptr<_Tp, _Dp> &, const unique_ptr<_Up, _Ep> &) | template<typename _Tp, typename _Dp, typename _Up, typename _Ep> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:725 |
| function_template | std::operator> | bool (const unique_ptr<_Tp, _Dp> &, nullptr_t) | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:731 |
| function_template | std::operator> | bool (nullptr_t, const __shared_ptr<_Tp, _Lp> &) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1264 |
| function_template | std::operator> | bool (nullptr_t, const shared_ptr<_Tp> &) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:414 |
| function_template | std::operator> | bool (nullptr_t, const unique_ptr<_Tp, _Dp> &) | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:737 |
| function_template | std::operator>= | bool (const __shared_ptr<_Tp, _Lp> &, nullptr_t) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1275 |
| function_template | std::operator>= | bool (const __shared_ptr<_Tp1, _Lp> &, const __shared_ptr<_Tp2, _Lp> &) noexcept | template<typename _Tp1, typename _Tp2, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1269 |
| function_template | std::operator>= | bool (const shared_ptr<_Tp1> &, const shared_ptr<_Tp2> &) noexcept | template<typename _Tp1, typename _Tp2> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:419 |
| function_template | std::operator>= | bool (const shared_ptr<_Tp> &, nullptr_t) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:425 |
| function_template | std::operator>= | bool (const unique_ptr<_Tp, _Dp> &, const unique_ptr<_Up, _Ep> &) | template<typename _Tp, typename _Dp, typename _Up, typename _Ep> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:744 |
| function_template | std::operator>= | bool (const unique_ptr<_Tp, _Dp> &, nullptr_t) | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:750 |
| function_template | std::operator>= | bool (nullptr_t, const __shared_ptr<_Tp, _Lp> &) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1280 |
| function_template | std::operator>= | bool (nullptr_t, const shared_ptr<_Tp> &) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:430 |
| function_template | std::operator>= | bool (nullptr_t, const unique_ptr<_Tp, _Dp> &) | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:755 |
| function_template | std::shared_ptr::operator= | shared_ptr<_Tp> &(const shared_ptr<_Tp1> &) noexcept | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:275 |
| function_template | std::shared_ptr::operator= | shared_ptr<_Tp> &(shared_ptr<_Tp1> &&) noexcept | template<class _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:300 |
| function_template | std::shared_ptr::operator= | shared_ptr<_Tp> &(std::auto_ptr<_Tp1> &&) | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:284 |
| function_template | std::shared_ptr::operator= | shared_ptr<_Tp> &(std::unique_ptr<_Tp1, _Del> &&) | template<typename _Tp1, typename _Del> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:308 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (_Sp_make_shared_tag, const _Alloc &, _Args &&...) | template<typename _Alloc, typename... _Args> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:317 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (_Tp1 *) | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:116 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (_Tp1 *, _Deleter) | template<typename _Tp1, typename _Deleter> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:133 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (_Tp1 *, _Deleter, _Alloc) | template<typename _Tp1, typename _Deleter, typename _Alloc> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:169 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (const shared_ptr<_Tp1> &) noexcept | template<typename _Tp1, typename = _Convertible<_Tp1*>> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:221 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (const shared_ptr<_Tp1> &, _Tp *) noexcept | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:210 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (const weak_ptr<_Tp1> &) | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:250 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (nullptr_t, _Deleter) | template<typename _Deleter> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:150 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (nullptr_t, _Deleter, _Alloc) | template<typename _Deleter, typename _Alloc> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:188 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (shared_ptr<_Tp1> &&) noexcept | template<typename _Tp1, typename = _Convertible<_Tp1*>> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:238 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (std::auto_ptr<_Tp1> &&) | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:255 |
| function_template | std::shared_ptr::shared_ptr<_Tp> | void (std::unique_ptr<_Tp1, _Del> &&) | template<typename _Tp1, typename _Del, typename = _Convertible<typename unique_ptr<_Tp1, _Del>::pointer>> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:262 |
| function_template | std::static_pointer_cast | __shared_ptr<_Tp, _Lp> (const __shared_ptr<_Tp1, _Lp> &) noexcept | template<typename _Tp, typename _Tp1, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1314 |
| function_template | std::static_pointer_cast | shared_ptr<_Tp> (const shared_ptr<_Tp1> &) noexcept | template<typename _Tp, typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:446 |
| function_template | std::swap | void (__shared_ptr<_Tp, _Lp> &, __shared_ptr<_Tp, _Lp> &) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1302 |
| function_template | std::swap | void (__weak_ptr<_Tp, _Lp> &, __weak_ptr<_Tp, _Lp> &) noexcept | template<typename _Tp, _Lock_policy _Lp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1490 |
| function_template | std::swap | void (shared_ptr<_Tp> &, shared_ptr<_Tp> &) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:440 |
| function_template | std::swap | void (unique_ptr<_Tp, _Dp> &, unique_ptr<_Tp, _Dp> &) noexcept | template<typename _Tp, typename _Dp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:643 |
| function_template | std::swap | void (weak_ptr<_Tp> &, weak_ptr<_Tp> &) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:533 |
| function_template | std::unique_ptr::operator= | typename enable_if<__and_<__safe_conversion_up<_Up, _Ep>, is_assignable<deleter_type &, _Ep &&>>::value, unique_ptr<_Tp, _Dp> &>::type (unique_ptr<_Up, _Ep> &&) noexcept | template<typename _Up, typename _Ep>; enable_if<__and_< __safe_conversion_up<_Up, _Ep>, is_assignable<deleter_type&, _Ep&&> >::value, unique_ptr&> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:272 |
| function_template | std::unique_ptr::operator= | typename enable_if<__and_<__safe_conversion_up<_Up, _Ep>, is_assignable<deleter_type &, _Ep &&>>::value, unique_ptr<type-parameter-0-0[], type-parameter-0-1> &>::type (unique_ptr<… | template<typename _Up, typename _Ep>; enable_if<__and_<__safe_conversion_up<_Up, _Ep>, is_assignable<deleter_type&, _Ep&&> >::value, unique_ptr&> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:540 |
| function_template | std::unique_ptr::reset | void (_Up) noexcept | template<typename _Up, typename = _Require< __or_<is_same<_Up, pointer>, __and_<is_same<pointer, element_type*>, is_pointer<_Up>, is_convertible< typename remove_pointer<_Up>::typ… |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:614 |
| function_template | std::unique_ptr::unique_ptr<_Tp, _Dp> | void (auto_ptr<_Up> &&) noexcept | template<typename _Up, typename = _Require< is_convertible<_Up*, _Tp*>, is_same<_Dp, default_delete<_Tp>>>> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:231 |
| function_template | std::unique_ptr::unique_ptr<_Tp, _Dp> | void (unique_ptr<_Up, _Ep> &&) noexcept | template<typename _Up, typename _Ep, typename = _Require< __safe_conversion_up<_Up, _Ep>, typename conditional<is_reference<_Dp>::value, is_same<_Ep, _Dp>, is_convertible<_Ep, _Dp… |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:223 |
| function_template | std::unique_ptr::unique_ptr<type-parameter-0-0[], type-parameter-0-1> | void (_Up) noexcept | template<typename _Up, typename = typename enable_if< __safe_conversion_raw<_Up>::value, bool>::type>; enable_if<__safe_conversion_raw<_Up>::value, bool> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:451 |
| function_template | std::unique_ptr::unique_ptr<type-parameter-0-0[], type-parameter-0-1> | void (_Up, typename conditional<is_reference<deleter_type>::value, deleter_type, const deleter_type &>::type) noexcept | template<typename _Up, typename = typename enable_if< __safe_conversion_raw<_Up>::value, bool>::type>; enable_if<__safe_conversion_raw<_Up>::value, bool> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:467 |
| function_template | std::unique_ptr::unique_ptr<type-parameter-0-0[], type-parameter-0-1> | void (_Up, typename remove_reference<deleter_type>::type &&) noexcept | template<typename _Up, typename = typename enable_if< __safe_conversion_raw<_Up>::value, bool>::type>; enable_if<__safe_conversion_raw<_Up>::value, bool> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:483 |
| function_template | std::unique_ptr::unique_ptr<type-parameter-0-0[], type-parameter-0-1> | void (unique_ptr<_Up, _Ep> &&) noexcept | template<typename _Up, typename _Ep, typename = _Require<__safe_conversion_up<_Up, _Ep>>> |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:498 |
| function_template | std::weak_ptr::operator= | weak_ptr<_Tp> &(const shared_ptr<_Tp1> &) noexcept | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:508 |
| function_template | std::weak_ptr::operator= | weak_ptr<_Tp> &(const weak_ptr<_Tp1> &) noexcept | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:500 |
| function_template | std::weak_ptr::operator= | weak_ptr<_Tp> &(weak_ptr<_Tp1> &&) noexcept | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:519 |
| function_template | std::weak_ptr::weak_ptr<_Tp> | void (const shared_ptr<_Tp1> &) noexcept | template<typename _Tp1, typename = _Convertible<_Tp1*>> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:480 |
| function_template | std::weak_ptr::weak_ptr<_Tp> | void (const weak_ptr<_Tp1> &) noexcept | template<typename _Tp1, typename = _Convertible<_Tp1*>> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:486 |
| function_template | std::weak_ptr::weak_ptr<_Tp> | void (weak_ptr<_Tp1> &&) noexcept | template<typename _Tp1, typename = _Convertible<_Tp1*>> |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:492 |
| macro | __cpp_lib_make_unique | 201304 |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:773 |
| member_function | std::auto_ptr::get | element_type *() const throw() |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:211 |
| member_function | std::auto_ptr::operator* | element_type &() const throw() |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:181 |
| member_function | std::auto_ptr::operator-> | element_type *() const throw() |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:194 |
| member_function | std::auto_ptr::operator= | auto_ptr<type-parameter-0-0> &(auto_ptr<type-parameter-0-0> &) throw() |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:136 |
| member_function | std::auto_ptr::operator= | auto_ptr<type-parameter-0-0> &(auto_ptr_ref<element_type>) throw() |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:264 |
| member_function | std::auto_ptr::release | element_type *() throw() |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:225 |
| member_function | std::auto_ptr::reset | void (element_type *) throw() | defaults=__p=0 |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:240 |
| member_function | std::bad_weak_ptr::what | const char *() const noexcept |  | virtual | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:71 |
| member_function | std::default_delete::operator() | void (_Tp *) const |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:70 |
| member_function | std::enable_shared_from_this::shared_from_this | shared_ptr<_Tp> () |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:572 |
| member_function | std::enable_shared_from_this::shared_from_this | shared_ptr<const _Tp> () const |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:576 |
| member_function | std::hash::operator() | size_t (const __shared_ptr<_Tp, _Lp> &) const noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr_base.h:1592 |
| member_function | std::hash::operator() | size_t (const shared_ptr<_Tp> &) const noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:645 |
| member_function | std::hash::operator() | size_t (const unique_ptr<_Tp, _Dp> &) const noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:764 |
| member_function | std::shared_ptr::operator= | shared_ptr<_Tp> &(const shared_ptr<_Tp> &) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:271 |
| member_function | std::shared_ptr::operator= | shared_ptr<_Tp> &(shared_ptr<_Tp> &&) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:292 |
| member_function | std::unique_ptr::get | pointer () const noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:307 |
| member_function | std::unique_ptr::get | pointer () const noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:567 |
| member_function | std::unique_ptr::get_deleter | const deleter_type &() const noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:317 |
| member_function | std::unique_ptr::get_deleter | const deleter_type &() const noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:577 |
| member_function | std::unique_ptr::get_deleter | deleter_type &() noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:312 |
| member_function | std::unique_ptr::get_deleter | deleter_type &() noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:572 |
| member_function | std::unique_ptr::operator* | typename add_lvalue_reference<element_type>::type () const |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:291 |
| member_function | std::unique_ptr::operator-> | pointer () const noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:299 |
| member_function | std::unique_ptr::operator= | unique_ptr<_Tp, _Dp> &(const unique_ptr<_Tp, _Dp> &) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:360 |
| member_function | std::unique_ptr::operator= | unique_ptr<_Tp, _Dp> &(nullptr_t) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:281 |
| member_function | std::unique_ptr::operator= | unique_ptr<_Tp, _Dp> &(unique_ptr<_Tp, _Dp> &&) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:252 |
| member_function | std::unique_ptr::operator= | unique_ptr<type-parameter-0-0[], type-parameter-0-1> &(const unique_ptr<type-parameter-0-0[], type-parameter-0-1> &) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:638 |
| member_function | std::unique_ptr::operator= | unique_ptr<type-parameter-0-0[], type-parameter-0-1> &(nullptr_t) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:549 |
| member_function | std::unique_ptr::operator= | unique_ptr<type-parameter-0-0[], type-parameter-0-1> &(unique_ptr<type-parameter-0-0[], type-parameter-0-1> &&) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:520 |
| member_function | std::unique_ptr::operator[] | typename std::add_lvalue_reference<element_type>::type (size_t) const |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:559 |
| member_function | std::unique_ptr::release | pointer () noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:328 |
| member_function | std::unique_ptr::release | pointer () noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:588 |
| member_function | std::unique_ptr::reset | void (nullptr_t) noexcept | defaults=nullptr_t=nullptr |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:623 |
| member_function | std::unique_ptr::reset | void (pointer) noexcept | defaults=__p=pointer() |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:342 |
| member_function | std::unique_ptr::swap | void (unique_ptr<_Tp, _Dp> &) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:352 |
| member_function | std::unique_ptr::swap | void (unique_ptr<type-parameter-0-0[], type-parameter-0-1> &) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:630 |
| member_function | std::weak_ptr::lock | shared_ptr<_Tp> () const noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:526 |
| member_function | std::weak_ptr::operator= | weak_ptr<_Tp> &(const weak_ptr<_Tp> &) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:496 |
| member_function | std::weak_ptr::operator= | weak_ptr<_Tp> &(weak_ptr<_Tp> &&) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/shared_ptr.h:515 |
| type_alias | std::auto_ptr::element_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:94 |
| type_alias | std::auto_ptr::element_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/backward/auto_ptr.h:289 |
| type_alias | std::unique_ptr::deleter_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:139 |
| type_alias | std::unique_ptr::deleter_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:401 |
| type_alias | std::unique_ptr::element_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:138 |
| type_alias | std::unique_ptr::element_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:400 |
| type_alias | std::unique_ptr::pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:137 |
| type_alias | std::unique_ptr::pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/unique_ptr.h:399 |
