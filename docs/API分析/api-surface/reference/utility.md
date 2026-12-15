# reference 公开面：utility

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class_partial_specialization | std::tuple_element |  | template<std::size_t __i, typename _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/utility:109 |
| class_partial_specialization | std::tuple_element |  | template<std::size_t __i, typename _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/utility:115 |
| class_partial_specialization | std::tuple_element |  | template<std::size_t __i, typename _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/utility:121 |
| class_partial_specialization | std::tuple_element |  | template<class _Tp1, class _Tp2> |  | utility | third_party/gcc-6.4/include/c++/6/utility:151 |
| class_partial_specialization | std::tuple_element |  | template<class _Tp1, class _Tp2> |  | utility | third_party/gcc-6.4/include/c++/6/utility:156 |
| class_partial_specialization | std::tuple_size |  | template<typename _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/utility:89 |
| class_partial_specialization | std::tuple_size |  | template<typename _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/utility:93 |
| class_partial_specialization | std::tuple_size |  | template<typename _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/utility:97 |
| class_partial_specialization | std::tuple_size |  | template<class _Tp1, class _Tp2> |  | utility | third_party/gcc-6.4/include/c++/6/utility:146 |
| class_template | std::integer_sequence |  | template<typename _Tp, _Tp... _Idx> |  | utility | third_party/gcc-6.4/include/c++/6/utility:296 |
| class_template | std::tuple_element |  | template<std::size_t __i, typename _Tp> |  | utility, array, vector, deque, list, forward_list, map, set, unordered_map, unordered_set, stack, queue | third_party/gcc-6.4/include/c++/6/utility:102 |
| class_template | std::tuple_size |  | template<typename _Tp> |  | utility, array, vector, deque, list, forward_list, map, set, unordered_map, unordered_set, stack, queue | third_party/gcc-6.4/include/c++/6/utility:84 |
| function_template | std::addressof | _Tp *(_Tp &) noexcept | template<typename _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/bits/move.h:135 |
| function_template | std::exchange | _Tp (_Tp &, _Up &&) | template<typename _Tp, typename _Up = _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/utility:254 |
| function_template | std::forward | _Tp &&(typename std::remove_reference<_Tp>::type &&) noexcept | template<typename _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/bits/move.h:87 |
| function_template | std::forward | _Tp &&(typename std::remove_reference<_Tp>::type &) noexcept | template<typename _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/bits/move.h:76 |
| function_template | std::get | _Tp &&(pair<_Tp, _Up> &&) noexcept | template<typename _Tp, typename _Up> |  | utility | third_party/gcc-6.4/include/c++/6/utility:231 |
| function_template | std::get | _Tp &&(pair<_Up, _Tp> &&) noexcept | template<typename _Tp, typename _Up> |  | utility | third_party/gcc-6.4/include/c++/6/utility:246 |
| function_template | std::get | _Tp &(pair<_Tp, _Up> &) noexcept | template<typename _Tp, typename _Up> |  | utility | third_party/gcc-6.4/include/c++/6/utility:221 |
| function_template | std::get | _Tp &(pair<_Up, _Tp> &) noexcept | template<typename _Tp, typename _Up> |  | utility | third_party/gcc-6.4/include/c++/6/utility:236 |
| function_template | std::get | const _Tp &(const pair<_Tp, _Up> &) noexcept | template<typename _Tp, typename _Up> |  | utility | third_party/gcc-6.4/include/c++/6/utility:226 |
| function_template | std::get | const _Tp &(const pair<_Up, _Tp> &) noexcept | template<typename _Tp, typename _Up> |  | utility | third_party/gcc-6.4/include/c++/6/utility:241 |
| function_template | std::get | const typename tuple_element<_Int, std::pair<_Tp1, _Tp2>>::type &(const std::pair<_Tp1, _Tp2> &) noexcept | template<std::size_t _Int, class _Tp1, class _Tp2> |  | utility | third_party/gcc-6.4/include/c++/6/utility:212 |
| function_template | std::get | typename tuple_element<_Int, std::pair<_Tp1, _Tp2>>::type &&(std::pair<_Tp1, _Tp2> &&) noexcept | template<std::size_t _Int, class _Tp1, class _Tp2> |  | utility | third_party/gcc-6.4/include/c++/6/utility:207 |
| function_template | std::get | typename tuple_element<_Int, std::pair<_Tp1, _Tp2>>::type &(std::pair<_Tp1, _Tp2> &) noexcept | template<std::size_t _Int, class _Tp1, class _Tp2> |  | utility | third_party/gcc-6.4/include/c++/6/utility:202 |
| function_template | std::move | typename std::remove_reference<_Tp>::type &&(_Tp &&) noexcept | template<typename _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/bits/move.h:101 |
| function_template | std::move_if_noexcept | typename conditional<__move_if_noexcept_cond<_Tp>::value, const _Tp &, _Tp &&>::type (_Tp &) noexcept | template<typename _Tp> |  | utility | third_party/gcc-6.4/include/c++/6/bits/move.h:121 |
| macro | __cpp_lib_exchange_function | 201304 |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:249 |
| macro | __cpp_lib_integer_sequence | 201304 |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:292 |
| macro | __cpp_lib_tuple_element_t | 201402 |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:127 |
| member_function | std::integer_sequence::size | size_t () |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:299 |
| type_alias | std::index_sequence |  |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:322 |
| type_alias | std::index_sequence_for |  |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:330 |
| type_alias | std::integer_sequence::value_type |  |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:298 |
| type_alias | std::make_index_sequence |  |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:326 |
| type_alias | std::make_integer_sequence |  |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:317 |
| type_alias | std::tuple_element::type |  |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:111 |
| type_alias | std::tuple_element::type |  |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:117 |
| type_alias | std::tuple_element::type |  |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:123 |
| type_alias | std::tuple_element::type |  |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:152 |
| type_alias | std::tuple_element::type |  |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:157 |
| type_alias | std::tuple_element_t |  |  |  | utility | third_party/gcc-6.4/include/c++/6/utility:130 |
