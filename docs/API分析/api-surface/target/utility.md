# target 公开面：utility

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class_partial_specialization | cxx14::tuple_element |  | template<::std::size_t _I, typename _Tp, ::std::size_t _Offset, ::std::size_t _Num> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:129 |
| class_partial_specialization | cxx14::tuple_element |  | template<typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:72 |
| class_partial_specialization | cxx14::tuple_element |  | template<typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:78 |
| class_partial_specialization | cxx14::tuple_size |  | template<typename _Tp, ::std::size_t _Offset, ::std::size_t _Num> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:122 |
| class_partial_specialization | cxx14::tuple_size |  | template<typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:67 |
| class_template | cxx14::index_sequence |  | template<typename _TL> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:161 |
| class_template | cxx14::index_sequence_for |  | template<typename _TL> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:178 |
| class_template | cxx14::integer_sequence |  | template<typename _Tp, typename _TL> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:138 |
| class_template | cxx14::make_index_sequence |  | template<::std::size_t _Num> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:168 |
| class_template | cxx14::make_integer_sequence |  | template<typename _Tp, _Tp _Num> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:152 |
| class_template | cxx14::seq_at |  | template<typename _TL, ::std::size_t _I> |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:186 |
| function_template | cxx14::get | tag<typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type> (const tag<pair<_Tp1, _Tp2> > &) | template<::std::size_t _Int, typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:161 |
| function_template | cxx14::get | typename detail::__pair_lref<typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type (pair<_Tp1, _Tp2> &) | template<::std::size_t _Int, typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:146 |
| function_template | cxx14::get | typename detail::__pair_param<typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type (const pair<_Tp1, _Tp2> &) | template<::std::size_t _Int, typename _Tp1, typename _Tp2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:154 |
| function_template | cxx14::swap | void (pair<_T1, _T2> &, pair<_T1, _T2> &) | template<typename _T1, typename _T2> |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:170 |
| type_alias | cxx14::index_sequence_for::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:181 |
| type_alias | cxx14::integer_sequence::value_type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:140 |
| type_alias | cxx14::make_index_sequence::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:171 |
| type_alias | cxx14::make_integer_sequence::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:155 |
| type_alias | cxx14::seq_at::integral_constant_type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:188 |
| type_alias | cxx14::seq_at::value_type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:189 |
| type_alias | cxx14::tuple_element::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:131 |
| type_alias | cxx14::tuple_element::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:74 |
| type_alias | cxx14::tuple_element::type |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/utility.hpp:80 |
| variable | cxx14::integer_sequence::size |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:146 |
| variable | cxx14::seq_at::value |  |  |  | cxx14/utility/utility.hpp | include/cxx14/utility/index_sequence.hpp:194 |
