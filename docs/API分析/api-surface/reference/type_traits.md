# reference 公开面：type_traits

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class_partial_specialization | std::common_type |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2238 |
| class_partial_specialization | std::common_type |  | template<typename _Tp, typename _Up> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2242 |
| class_partial_specialization | std::common_type |  | template<typename _Tp, typename _Up, typename... _Vp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2247 |
| class_partial_specialization | std::conditional |  | template<typename _Iftrue, typename _Iffalse> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2184 |
| class_partial_specialization | std::enable_if |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2170 |
| class_partial_specialization | std::extent |  | template<typename _Tp, unsigned _Uint, std::size_t _Size> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1499 |
| class_partial_specialization | std::extent |  | template<typename _Tp, unsigned _Uint> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1506 |
| class_partial_specialization | std::is_array |  | template<typename _Tp, std::size_t _Size> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:360 |
| class_partial_specialization | std::is_array |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:364 |
| class_partial_specialization | std::is_const |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:656 |
| class_partial_specialization | std::is_function |  | template<typename _Res, typename... _ArgTypes> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:536 |
| class_partial_specialization | std::is_function |  | template<typename _Res, typename... _ArgTypes> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:548 |
| class_partial_specialization | std::is_lvalue_reference |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:387 |
| class_partial_specialization | std::is_rvalue_reference |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:396 |
| class_partial_specialization | std::is_same |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1521 |
| class_partial_specialization | std::is_volatile |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:665 |
| class_partial_specialization | std::rank |  | template<typename _Tp, std::size_t _Size> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1486 |
| class_partial_specialization | std::rank |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1490 |
| class_partial_specialization | std::remove_all_extents |  | template<typename _Tp, std::size_t _Size> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1972 |
| class_partial_specialization | std::remove_all_extents |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1976 |
| class_partial_specialization | std::remove_const |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1571 |
| class_partial_specialization | std::remove_extent |  | template<typename _Tp, std::size_t _Size> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1959 |
| class_partial_specialization | std::remove_extent |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1963 |
| class_partial_specialization | std::remove_reference |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1646 |
| class_partial_specialization | std::remove_reference |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1650 |
| class_partial_specialization | std::remove_volatile |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1580 |
| class_partial_specialization | std::result_of |  | template<typename _Functor, typename... _ArgTypes> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2496 |
| class_template | std::add_const |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1593 |
| class_template | std::add_cv |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1603 |
| class_template | std::add_lvalue_reference |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1663 |
| class_template | std::add_pointer |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2016 |
| class_template | std::add_rvalue_reference |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1677 |
| class_template | std::add_volatile |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1598 |
| class_template | std::aligned_storage |  | template<std::size_t _Len, std::size_t _Align = __alignof__(typename __aligned_storage_msa<_Len>::__type)> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2052 |
| class_template | std::aligned_union |  | template<size_t _Len, typename... _Types> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2090 |
| class_template | std::alignment_of |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1477 |
| class_template | std::common_type |  | template<typename... _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2189 |
| class_template | std::conditional |  | template<bool _Cond, typename _Iftrue, typename _Iffalse> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2179 |
| class_template | std::decay |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2130 |
| class_template | std::enable_if |  | template<bool, typename _Tp = void> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2165 |
| class_template | std::extent |  | template<typename, unsigned _Uint> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1495 |
| class_template | std::has_trivial_copy_assign |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1462 |
| class_template | std::has_trivial_copy_constructor |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1456 |
| class_template | std::has_trivial_default_constructor |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1450 |
| class_template | std::has_virtual_destructor |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1468 |
| class_template | std::integral_constant |  | template<typename _Tp, _Tp __v> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:69 |
| class_template | std::is_abstract |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:722 |
| class_template | std::is_arithmetic |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:584 |
| class_template | std::is_array |  | template<typename> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:356 |
| class_template | std::is_assignable |  | template<typename _Tp, typename _Up> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1270 |
| class_template | std::is_base_of |  | template<typename _Base, typename _Derived> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1526 |
| class_template | std::is_class |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:446 |
| class_template | std::is_compound |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:614 |
| class_template | std::is_const |  | template<typename> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:652 |
| class_template | std::is_constructible |  | template<typename _Tp, typename... _Args> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1126 |
| class_template | std::is_convertible |  | template<typename _From, typename _To> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1558 |
| class_template | std::is_copy_assignable |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1288 |
| class_template | std::is_copy_constructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1144 |
| class_template | std::is_default_constructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:917 |
| class_template | std::is_destructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:821 |
| class_template | std::is_empty |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:701 |
| class_template | std::is_enum |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:434 |
| class_template | std::is_final |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:715 |
| class_template | std::is_floating_point |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:350 |
| class_template | std::is_function |  | template<typename> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:452 |
| class_template | std::is_fundamental |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:590 |
| class_template | std::is_integral |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:322 |
| class_template | std::is_literal_type |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:695 |
| class_template | std::is_lvalue_reference |  | template<typename> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:383 |
| class_template | std::is_member_function_pointer |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:427 |
| class_template | std::is_member_object_pointer |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:412 |
| class_template | std::is_member_pointer |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:627 |
| class_template | std::is_move_assignable |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1306 |
| class_template | std::is_move_constructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1162 |
| class_template | std::is_nothrow_assignable |  | template<typename _Tp, typename _Up> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1317 |
| class_template | std::is_nothrow_constructible |  | template<typename _Tp, typename... _Args> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1211 |
| class_template | std::is_nothrow_copy_assignable |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1336 |
| class_template | std::is_nothrow_copy_constructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1230 |
| class_template | std::is_nothrow_default_constructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1188 |
| class_template | std::is_nothrow_destructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:869 |
| class_template | std::is_nothrow_move_assignable |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1354 |
| class_template | std::is_nothrow_move_constructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1248 |
| class_template | std::is_null_pointer |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:563 |
| class_template | std::is_object |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:597 |
| class_template | std::is_pod |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:689 |
| class_template | std::is_pointer |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:377 |
| class_template | std::is_polymorphic |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:707 |
| class_template | std::is_reference |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:577 |
| class_template | std::is_rvalue_reference |  | template<typename> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:392 |
| class_template | std::is_same |  | template<typename, typename> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1517 |
| class_template | std::is_scalar |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:607 |
| class_template | std::is_signed |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:738 |
| class_template | std::is_standard_layout |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:682 |
| class_template | std::is_trivial |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:670 |
| class_template | std::is_trivially_assignable |  | template<typename _Tp, typename _Up> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1419 |
| class_template | std::is_trivially_constructible |  | template<typename _Tp, typename... _Args> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1360 |
| class_template | std::is_trivially_copy_assignable |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1427 |
| class_template | std::is_trivially_copy_constructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1403 |
| class_template | std::is_trivially_copyable |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:676 |
| class_template | std::is_trivially_default_constructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1367 |
| class_template | std::is_trivially_destructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1443 |
| class_template | std::is_trivially_move_assignable |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1435 |
| class_template | std::is_trivially_move_constructible |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1411 |
| class_template | std::is_union |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:440 |
| class_template | std::is_unsigned |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:744 |
| class_template | std::is_void |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:211 |
| class_template | std::is_volatile |  | template<typename> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:661 |
| class_template | std::make_signed |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1934 |
| class_template | std::make_unsigned |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1830 |
| class_template | std::rank |  | template<typename> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1482 |
| class_template | std::remove_all_extents |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1968 |
| class_template | std::remove_const |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1567 |
| class_template | std::remove_cv |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1585 |
| class_template | std::remove_extent |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1955 |
| class_template | std::remove_pointer |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2001 |
| class_template | std::remove_reference |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1642 |
| class_template | std::remove_volatile |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1576 |
| class_template | std::result_of |  | template<typename _Signature> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2277 |
| class_template | std::underlying_type |  | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2254 |
| conversion_function | std::integral_constant::operator type-parameter-0-0 | value_type () const |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:74 |
| function_template | std::declval | typename add_rvalue_reference<_Tp>::type () noexcept | template<typename _Tp> |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:759 |
| function_template | std::swap | typename enable_if<__and_<is_move_constructible<_Tp>, is_move_assignable<_Tp>>::value>::type (_Tp &, _Tp &) noexcept(__and_<is_nothrow_move_constructible<_Tp>, is_nothrow_move_ass… | template<typename _Tp>; enable_if<__and_<is_move_constructible<_Tp>, is_move_assignable<_Tp>>::value> |  | type_traits, utility | third_party/gcc-6.4/include/c++/6/type_traits:2605 |
| function_template | std::swap | typename enable_if<__is_swappable<_Tp>::value>::type (_Tp (&)[_Nm], _Tp (&)[_Nm]) noexcept(__is_nothrow_swappable<_Tp>::value) | template<typename _Tp, size_t _Nm>; enable_if<__is_swappable<_Tp>::value> |  | type_traits, utility | third_party/gcc-6.4/include/c++/6/type_traits:2612 |
| macro | __cpp_lib_integral_constant_callable | 201304 |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:77 |
| macro | __cpp_lib_is_final | 201402L |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:712 |
| macro | __cpp_lib_is_null_pointer | 201309 |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:551 |
| macro | __cpp_lib_result_of_sfinae | 201210 |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2281 |
| macro | __cpp_lib_transformation_trait_aliases | 201304 |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1611 |
| member_function | std::integral_constant::operator() | value_type () const |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:79 |
| struct | std::make_signed |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1939 |
| struct | std::make_unsigned |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1835 |
| type_alias | std::add_const::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1594 |
| type_alias | std::add_const_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1627 |
| type_alias | std::add_cv::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1606 |
| type_alias | std::add_cv_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1635 |
| type_alias | std::add_lvalue_reference_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1688 |
| type_alias | std::add_pointer_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2027 |
| type_alias | std::add_rvalue_reference_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1692 |
| type_alias | std::add_volatile::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1599 |
| type_alias | std::add_volatile_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1631 |
| type_alias | std::aligned_storage_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2512 |
| type_alias | std::aligned_union::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2102 |
| type_alias | std::aligned_union_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2515 |
| type_alias | std::common_type::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2239 |
| type_alias | std::common_type_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2531 |
| type_alias | std::conditional::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2180 |
| type_alias | std::conditional::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2185 |
| type_alias | std::conditional_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2527 |
| type_alias | std::decay::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2135 |
| type_alias | std::decay_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2519 |
| type_alias | std::enable_if::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2171 |
| type_alias | std::enable_if_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2523 |
| type_alias | std::false_type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:90 |
| type_alias | std::integral_constant::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:73 |
| type_alias | std::integral_constant::value_type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:72 |
| type_alias | std::make_signed::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1935 |
| type_alias | std::make_signed_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1944 |
| type_alias | std::make_unsigned::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1831 |
| type_alias | std::make_unsigned_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1948 |
| type_alias | std::remove_all_extents::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1969 |
| type_alias | std::remove_all_extents::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1973 |
| type_alias | std::remove_all_extents::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1977 |
| type_alias | std::remove_all_extents_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1986 |
| type_alias | std::remove_const::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1568 |
| type_alias | std::remove_const::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1572 |
| type_alias | std::remove_const_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1615 |
| type_alias | std::remove_cv::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1588 |
| type_alias | std::remove_cv_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1623 |
| type_alias | std::remove_extent::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1956 |
| type_alias | std::remove_extent::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1960 |
| type_alias | std::remove_extent::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1964 |
| type_alias | std::remove_extent_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1982 |
| type_alias | std::remove_pointer_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2023 |
| type_alias | std::remove_reference::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1643 |
| type_alias | std::remove_reference::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1647 |
| type_alias | std::remove_reference::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1651 |
| type_alias | std::remove_reference_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1684 |
| type_alias | std::remove_volatile::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1577 |
| type_alias | std::remove_volatile::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1581 |
| type_alias | std::remove_volatile_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:1619 |
| type_alias | std::result_of_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2539 |
| type_alias | std::true_type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:87 |
| type_alias | std::uint_least16_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:44 |
| type_alias | std::uint_least32_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:45 |
| type_alias | std::underlying_type::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2256 |
| type_alias | std::underlying_type_t |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2535 |
| union | std::aligned_storage::type |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2054 |
| variable | std::aligned_union::alignment_value |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:2106 |
| variable | std::integral_constant::value |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:84 |
| variable | std::integral_constant::value |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:84 |
| variable | std::integral_constant::value |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:84 |
| variable | std::integral_constant::value |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:84 |
| variable | std::integral_constant::value |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:84 |
| variable | std::integral_constant::value |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:84 |
| variable | std::integral_constant::value |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:84 |
| variable | std::integral_constant::value |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:84 |
| variable | std::integral_constant::value |  |  |  | type_traits | third_party/gcc-6.4/include/c++/6/type_traits:84 |
