# target 公开面：utility

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class_partial_specialization | cxx14::tuple_element |  | template<::std::size_t _I, typename _Tp, ::std::size_t _Offset, ::std::size_t _Num> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:132 |
| class_partial_specialization | cxx14::tuple_element |  | template<typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:96 |
| class_partial_specialization | cxx14::tuple_element |  | template<typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:102 |
| class_partial_specialization | cxx14::tuple_size |  | template<typename _Tp, ::std::size_t _Offset, ::std::size_t _Num> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:125 |
| class_partial_specialization | cxx14::tuple_size |  | template<typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:91 |
| class_template | cxx14::index_sequence |  | template<typename _TL> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:164 |
| class_template | cxx14::index_sequence_for |  | template<typename _TL> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:181 |
| class_template | cxx14::integer_sequence |  | template<typename _Tp, typename _TL> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:141 |
| class_template | cxx14::make_index_sequence |  | template<::std::size_t _Num> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:171 |
| class_template | cxx14::make_integer_sequence |  | template<typename _Tp, _Tp _Num> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:155 |
| class_template | cxx14::seq_at |  | template<typename _TL, ::std::size_t _I> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:189 |
| function_template | cxx14::get | typename detail::__pair_lref<_Tp>::type (pair<_Tp, _Up> &) throw() | template<typename _Tp, typename _Up> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:273 |
| function_template | cxx14::get | typename detail::__pair_lref<_Tp>::type (pair<_Up, _Tp> &) throw() | template<typename _Tp, typename _Up> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:287 |
| function_template | cxx14::get | typename detail::__pair_lref<typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type (pair<_Tp1, _Tp2> &) throw() | template<::std::size_t _Int, typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:237 |
| function_template | cxx14::get | typename detail::__pair_param<_Tp>::type (const pair<_Tp, _Up> &) throw() | template<typename _Tp, typename _Up> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:280 |
| function_template | cxx14::get | typename detail::__pair_param<_Tp>::type (const pair<_Up, _Tp> &) throw() | template<typename _Tp, typename _Up> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:294 |
| function_template | cxx14::get | typename detail::__pair_param<typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type (const pair<_Tp1, _Tp2> &) throw() | template<::std::size_t _Int, typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:245 |
| function_template | cxx14::get | typename detail::__pair_rvalue_get_result<_Tp>::type (const tag<pair<_Tp, _Up> > &) throw() | template<typename _Tp, typename _Up> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:304 |
| function_template | cxx14::get | typename detail::__pair_rvalue_get_result<_Tp>::type (const tag<pair<_Up, _Tp> > &) throw() | template<typename _Tp, typename _Up> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:313 |
| function_template | cxx14::get | typename detail::__pair_rvalue_get_result<typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type (const tag<pair<_Tp1, _Tp2> > &) throw() | template<::std::size_t _Int, typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:253 |
| function_template | cxx14::swap | void (pair<_T1, _T2> &, pair<_T1, _T2> &) | template<typename _T1, typename _T2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:323 |
| type_alias | cxx14::index_sequence_for::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:184 |
| type_alias | cxx14::integer_sequence::value_type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:143 |
| type_alias | cxx14::make_index_sequence::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:174 |
| type_alias | cxx14::make_integer_sequence::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:158 |
| type_alias | cxx14::seq_at::integral_constant_type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:191 |
| type_alias | cxx14::seq_at::value_type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:192 |
| type_alias | cxx14::tuple_element::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:134 |
| type_alias | cxx14::tuple_element::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:98 |
| type_alias | cxx14::tuple_element::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:104 |
| variable | cxx14::integer_sequence::size |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:149 |
| variable | cxx14::seq_at::value |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:197 |
