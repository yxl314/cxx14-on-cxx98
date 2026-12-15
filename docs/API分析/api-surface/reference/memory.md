# reference 公开面：memory

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class | std::allocator |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:68 |
| class | std::allocator |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:173 |
| class | std::allocator |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:174 |
| class_partial_specialization | std::allocator_traits |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:384 |
| class_partial_specialization | std::pointer_traits |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:123 |
| class_template | std::allocator |  | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:108 |
| class_template | std::allocator::rebind |  | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:78 |
| class_template | std::allocator::rebind |  | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:120 |
| class_template | std::allocator_traits |  | template<typename _Alloc> |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:83 |
| class_template | std::pointer_traits |  | template<typename _Ptr> |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:78 |
| class_template | std::raw_storage_iterator |  | template<class _OutputIterator, class _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_raw_storage_iter.h:68 |
| constructor | std::allocator::allocator<type-parameter-0-0> | allocator() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:131 |
| constructor | std::allocator::allocator<type-parameter-0-0> | allocator(const allocator& __a) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:133 |
| constructor | std::raw_storage_iterator::raw_storage_iterator<_OutputIterator, _Tp> | raw_storage_iterator(_OutputIterator __x) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_raw_storage_iter.h:76 |
| destructor | std::allocator::~allocator<type-parameter-0-0> | ~allocator() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:139 |
| enum | std::pointer_safety |  |  |  | memory | third_party/gcc-6.4/include/c++/6/memory:131 |
| enumerator | std::pointer_safety::preferred |  |  |  | memory | third_party/gcc-6.4/include/c++/6/memory:131 |
| enumerator | std::pointer_safety::relaxed |  |  |  | memory | third_party/gcc-6.4/include/c++/6/memory:131 |
| enumerator | std::pointer_safety::strict |  |  |  | memory | third_party/gcc-6.4/include/c++/6/memory:131 |
| function | std::align | void *(size_t, size_t, void *&, size_t &) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/memory:115 |
| function | std::declare_no_pointers | void (char *, size_t) |  |  | memory | third_party/gcc-6.4/include/c++/6/memory:141 |
| function | std::declare_reachable | void (void *) |  |  | memory | third_party/gcc-6.4/include/c++/6/memory:134 |
| function | std::get_pointer_safety | pointer_safety () noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/memory:147 |
| function | std::undeclare_no_pointers | void (char *, size_t) |  |  | memory | third_party/gcc-6.4/include/c++/6/memory:144 |
| function_template | std::allocator::allocator<type-parameter-0-0> | void (const allocator<_Tp1> &) throw() | template<typename _Tp1> |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:137 |
| function_template | std::allocator::construct | void (_Up *, _Args &&...) | template<typename _Up, typename... _Args> |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:90 |
| function_template | std::allocator::destroy | void (_Up *) | template<typename _Up> |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:95 |
| function_template | std::allocator_traits::construct | auto (_Alloc &, _Tp *, _Args &&...) -> decltype(_S_construct(__a, __p, std::forward<_Args>(__args)...)) | template<typename _Tp, typename... _Args> |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:342 |
| function_template | std::allocator_traits::construct | void (allocator_type &, _Up *, _Args &&...) | template<typename _Up, typename... _Args> |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:474 |
| function_template | std::allocator_traits::destroy | void (_Alloc &, _Tp *) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:355 |
| function_template | std::allocator_traits::destroy | void (allocator_type &, _Up *) | template<typename _Up> |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:486 |
| function_template | std::operator!= | bool (const allocator<_T1> &, const allocator<_T2> &) noexcept | template<typename _T1, typename _T2> |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:158 |
| function_template | std::operator!= | bool (const allocator<_Tp> &, const allocator<_Tp> &) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:164 |
| function_template | std::operator== | bool (const allocator<_T1> &, const allocator<_T2> &) noexcept | template<typename _T1, typename _T2> |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:146 |
| function_template | std::operator== | bool (const allocator<_Tp> &, const allocator<_Tp> &) noexcept | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:152 |
| function_template | std::undeclare_reachable | _Tp *(_Tp *) | template<typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/memory:138 |
| function_template | std::uninitialized_copy | _ForwardIterator (_InputIterator, _InputIterator, _ForwardIterator) | template<typename _InputIterator, typename _ForwardIterator> |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_uninitialized.h:107 |
| function_template | std::uninitialized_copy_n | _ForwardIterator (_InputIterator, _Size, _ForwardIterator) | template<typename _InputIterator, typename _Size, typename _ForwardIterator> |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_uninitialized.h:679 |
| function_template | std::uninitialized_fill | void (_ForwardIterator, _ForwardIterator, const _Tp &) | template<typename _ForwardIterator, typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_uninitialized.h:173 |
| function_template | std::uninitialized_fill_n | _ForwardIterator (_ForwardIterator, _Size, const _Tp &) | template<typename _ForwardIterator, typename _Size, typename _Tp> |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_uninitialized.h:236 |
| macro | __cpp_lib_allocator_is_always_equal | 201411 |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:54 |
| macro | __cpp_lib_allocator_traits_is_always_equal | 201411 |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:39 |
| macro | __cpp_lib_incomplete_container_elements | 201505 |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:52 |
| member_function | std::allocator_traits::allocate | pointer (_Alloc &, size_type) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:300 |
| member_function | std::allocator_traits::allocate | pointer (_Alloc &, size_type, const_void_pointer) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:315 |
| member_function | std::allocator_traits::allocate | pointer (allocator_type &, size_type) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:435 |
| member_function | std::allocator_traits::allocate | pointer (allocator_type &, size_type, const_void_pointer) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:449 |
| member_function | std::allocator_traits::deallocate | void (_Alloc &, pointer, size_type) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:327 |
| member_function | std::allocator_traits::deallocate | void (allocator_type &, pointer, size_type) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:461 |
| member_function | std::allocator_traits::max_size | size_type (const _Alloc &) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:366 |
| member_function | std::allocator_traits::max_size | size_type (const allocator_type &) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:495 |
| member_function | std::allocator_traits::select_on_container_copy_construction | _Alloc (const _Alloc &) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:378 |
| member_function | std::allocator_traits::select_on_container_copy_construction | allocator_type (const allocator_type &) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:504 |
| member_function | std::pointer_traits::pointer_to | _Ptr (__make_not_void<element_type> &) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:111 |
| member_function | std::pointer_traits::pointer_to | pointer (__make_not_void<element_type> &) noexcept |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:141 |
| member_function | std::raw_storage_iterator::base | _OutputIterator () const |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_raw_storage_iter.h:117 |
| member_function | std::raw_storage_iterator::operator* | raw_storage_iterator<_OutputIterator, _Tp> &() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_raw_storage_iter.h:80 |
| member_function | std::raw_storage_iterator::operator++ | raw_storage_iterator<_OutputIterator, _Tp> &() |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_raw_storage_iter.h:101 |
| member_function | std::raw_storage_iterator::operator++ | raw_storage_iterator<_OutputIterator, _Tp> (int) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_raw_storage_iter.h:108 |
| member_function | std::raw_storage_iterator::operator= | raw_storage_iterator<_OutputIterator, _Tp> &(_Tp &&) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_raw_storage_iter.h:93 |
| member_function | std::raw_storage_iterator::operator= | raw_storage_iterator<_OutputIterator, _Tp> &(const _Tp &) |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/stl_raw_storage_iter.h:83 |
| type_alias | std::allocator::const_pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:74 |
| type_alias | std::allocator::const_pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:114 |
| type_alias | std::allocator::const_reference |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:116 |
| type_alias | std::allocator::difference_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:72 |
| type_alias | std::allocator::difference_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:112 |
| type_alias | std::allocator::is_always_equal |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:86 |
| type_alias | std::allocator::is_always_equal |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:128 |
| type_alias | std::allocator::pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:73 |
| type_alias | std::allocator::pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:113 |
| type_alias | std::allocator::propagate_on_container_move_assignment |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:84 |
| type_alias | std::allocator::propagate_on_container_move_assignment |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:126 |
| type_alias | std::allocator::rebind::other |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:79 |
| type_alias | std::allocator::rebind::other |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:121 |
| type_alias | std::allocator::reference |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:115 |
| type_alias | std::allocator::size_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:71 |
| type_alias | std::allocator::size_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:111 |
| type_alias | std::allocator::value_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:75 |
| type_alias | std::allocator::value_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/allocator.h:117 |
| type_alias | std::allocator_traits::allocator_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:86 |
| type_alias | std::allocator_traits::allocator_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:387 |
| type_alias | std::allocator_traits::const_pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:135 |
| type_alias | std::allocator_traits::const_pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:395 |
| type_alias | std::allocator_traits::const_void_pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:151 |
| type_alias | std::allocator_traits::const_void_pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:401 |
| type_alias | std::allocator_traits::difference_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:159 |
| type_alias | std::allocator_traits::difference_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:404 |
| type_alias | std::allocator_traits::is_always_equal |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:202 |
| type_alias | std::allocator_traits::is_always_equal |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:419 |
| type_alias | std::allocator_traits::pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:95 |
| type_alias | std::allocator_traits::pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:392 |
| type_alias | std::allocator_traits::propagate_on_container_copy_assignment |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:175 |
| type_alias | std::allocator_traits::propagate_on_container_copy_assignment |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:410 |
| type_alias | std::allocator_traits::propagate_on_container_move_assignment |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:184 |
| type_alias | std::allocator_traits::propagate_on_container_move_assignment |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:413 |
| type_alias | std::allocator_traits::propagate_on_container_swap |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:193 |
| type_alias | std::allocator_traits::propagate_on_container_swap |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:416 |
| type_alias | std::allocator_traits::rebind_alloc |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:206 |
| type_alias | std::allocator_traits::rebind_alloc |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:422 |
| type_alias | std::allocator_traits::rebind_traits |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:208 |
| type_alias | std::allocator_traits::rebind_traits |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:425 |
| type_alias | std::allocator_traits::size_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:167 |
| type_alias | std::allocator_traits::size_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:407 |
| type_alias | std::allocator_traits::value_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:88 |
| type_alias | std::allocator_traits::value_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:389 |
| type_alias | std::allocator_traits::void_pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:143 |
| type_alias | std::allocator_traits::void_pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/alloc_traits.h:398 |
| type_alias | std::pointer_traits::difference_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:103 |
| type_alias | std::pointer_traits::difference_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:130 |
| type_alias | std::pointer_traits::element_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:99 |
| type_alias | std::pointer_traits::element_type |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:128 |
| type_alias | std::pointer_traits::pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:96 |
| type_alias | std::pointer_traits::pointer |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:126 |
| type_alias | std::pointer_traits::rebind |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:108 |
| type_alias | std::pointer_traits::rebind |  |  |  | memory | third_party/gcc-6.4/include/c++/6/bits/ptr_traits.h:133 |
