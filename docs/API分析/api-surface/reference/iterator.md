# reference 公开面：iterator

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class_partial_specialization | std::iterator_traits |  | template<typename _Tp> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:178 |
| class_partial_specialization | std::iterator_traits |  | template<typename _Tp> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:189 |
| class_template | std::back_insert_iterator |  | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:449 |
| class_template | std::front_insert_iterator |  | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:541 |
| class_template | std::insert_iterator |  | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:636 |
| class_template | std::istream_iterator |  | template<typename _Tp, typename _CharT = char, typename _Traits = char_traits<_CharT>, typename _Dist = ptrdiff_t> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:49 |
| class_template | std::istreambuf_iterator |  | template<typename _CharT, typename _Traits> |  | algorithm, numeric, memory, iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:50 |
| class_template | std::iterator |  | template<typename _Category, typename _Tp, typename _Distance = ptrdiff_t, typename _Pointer = _Tp*, typename _Reference = _Tp&> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:118 |
| class_template | std::iterator_traits |  | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:162 |
| class_template | std::move_iterator |  | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1007 |
| class_template | std::ostream_iterator |  | template<typename _Tp, typename _CharT = char, typename _Traits = char_traits<_CharT>> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:154 |
| class_template | std::ostreambuf_iterator |  | template<typename _CharT, typename _Traits> |  | algorithm, numeric, memory, iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:216 |
| class_template | std::reverse_iterator |  | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:97 |
| class_template | std::valarray |  | template<typename _Tp> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:102 |
| constructor | std::back_insert_iterator::back_insert_iterator<_Container> | back_insert_iterator(_Container& __x) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:461 |
| constructor | std::front_insert_iterator::front_insert_iterator<_Container> | front_insert_iterator(_Container& __x) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:552 |
| constructor | std::insert_iterator::insert_iterator<_Container> | insert_iterator(_Container& __x, typename _Container::iterator __i) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:651 |
| constructor | std::istream_iterator::istream_iterator<_Tp, _CharT, _Traits, _Dist> | istream_iterator() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:64 |
| constructor | std::istream_iterator::istream_iterator<_Tp, _CharT, _Traits, _Dist> | istream_iterator(const istream_iterator& __obj) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:72 |
| constructor | std::istream_iterator::istream_iterator<_Tp, _CharT, _Traits, _Dist> | istream_iterator(istream_type& __s) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:68 |
| constructor | std::istreambuf_iterator::istreambuf_iterator<_CharT, _Traits> | istreambuf_iterator() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:102 |
| constructor | std::istreambuf_iterator::istreambuf_iterator<_CharT, _Traits> | istreambuf_iterator(const istreambuf_iterator&) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:106 |
| constructor | std::istreambuf_iterator::istreambuf_iterator<_CharT, _Traits> | istreambuf_iterator(istream_type& __s) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:112 |
| constructor | std::istreambuf_iterator::istreambuf_iterator<_CharT, _Traits> | istreambuf_iterator(streambuf_type* __s) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:116 |
| constructor | std::move_iterator::move_iterator<_Iterator> | move_iterator() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1028 |
| constructor | std::move_iterator::move_iterator<_Iterator> | move_iterator(iterator_type __i) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1032 |
| constructor | std::ostream_iterator::ostream_iterator<_Tp, _CharT, _Traits> | ostream_iterator(const ostream_iterator& __obj) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:187 |
| constructor | std::ostream_iterator::ostream_iterator<_Tp, _CharT, _Traits> | ostream_iterator(ostream_type& __s) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:171 |
| constructor | std::ostream_iterator::ostream_iterator<_Tp, _CharT, _Traits> | ostream_iterator(ostream_type& __s, const _CharT* __c) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:183 |
| constructor | std::ostreambuf_iterator::ostreambuf_iterator<_CharT, _Traits> | ostreambuf_iterator(ostream_type& __s) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:241 |
| constructor | std::ostreambuf_iterator::ostreambuf_iterator<_CharT, _Traits> | ostreambuf_iterator(streambuf_type* __s) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:245 |
| constructor | std::reverse_iterator::reverse_iterator<_Iterator> | reverse_iterator() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:121 |
| constructor | std::reverse_iterator::reverse_iterator<_Iterator> | reverse_iterator(const reverse_iterator& __x) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:132 |
| constructor | std::reverse_iterator::reverse_iterator<_Iterator> | reverse_iterator(iterator_type __x) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:127 |
| destructor | std::istreambuf_iterator::~istreambuf_iterator<_CharT, _Traits> | ~istreambuf_iterator() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:108 |
| function_template | std::advance | void (_InputIterator &, _Distance) | template<typename _InputIterator, typename _Distance> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_funcs.h:194 |
| function_template | std::back_inserter | back_insert_iterator<_Container> (_Container &) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:527 |
| function_template | std::begin | _Tp *(_Tp (&)[_Nm]) | template<typename _Tp, size_t _Nm> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:87 |
| function_template | std::begin | _Tp *(valarray<_Tp> &) | template<typename _Tp> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:104 |
| function_template | std::begin | auto (_Container &) -> decltype(__cont.begin()) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:48 |
| function_template | std::begin | auto (const _Container &) -> decltype(__cont.begin()) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:58 |
| function_template | std::begin | const _Tp *(const valarray<_Tp> &) | template<typename _Tp> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:105 |
| function_template | std::cbegin | auto (const _Container &) noexcept(noexcept(std::begin(__cont))) -> decltype(std::begin(__cont)) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:116 |
| function_template | std::cend | auto (const _Container &) noexcept(noexcept(std::end(__cont))) -> decltype(std::end(__cont)) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:127 |
| function_template | std::copy | typename __gnu_cxx::__enable_if<__is_char<_CharT2>::__value, ostreambuf_iterator<_CharT2>>::__type (istreambuf_iterator<_CharT2>, istreambuf_iterator<_CharT2>, ostreambuf_iterator… | template<typename _CharT2> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:74 |
| function_template | std::copy | typename __gnu_cxx::__enable_if<__is_char<_CharT>::__value, ostreambuf_iterator<_CharT>>::__type (istreambuf_iterator<_CharT>, istreambuf_iterator<_CharT>, ostreambuf_iterator<_Ch… | template<typename _CharT> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:293 |
| function_template | std::crbegin | auto (const _Container &) -> decltype(std::rbegin(__cont)) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:218 |
| function_template | std::crend | auto (const _Container &) -> decltype(std::rend(__cont)) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:228 |
| function_template | std::distance | typename iterator_traits<_InputIterator>::difference_type (_InputIterator, _InputIterator) | template<typename _InputIterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_funcs.h:135 |
| function_template | std::end | _Tp *(_Tp (&)[_Nm]) | template<typename _Tp, size_t _Nm> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:97 |
| function_template | std::end | _Tp *(valarray<_Tp> &) | template<typename _Tp> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:106 |
| function_template | std::end | auto (_Container &) -> decltype(__cont.end()) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:68 |
| function_template | std::end | auto (const _Container &) -> decltype(__cont.end()) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:78 |
| function_template | std::end | const _Tp *(const valarray<_Tp> &) | template<typename _Tp> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:107 |
| function_template | std::find | typename __gnu_cxx::__enable_if<__is_char<_CharT>::__value, istreambuf_iterator<_CharT>>::__type (istreambuf_iterator<_CharT>, istreambuf_iterator<_CharT>, const _CharT &) | template<typename _CharT> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:369 |
| function_template | std::front_inserter | front_insert_iterator<_Container> (_Container &) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:618 |
| function_template | std::inserter | insert_iterator<_Container> (_Container &, _Iterator) | template<typename _Container, typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:732 |
| function_template | std::make_move_iterator | move_iterator<_Iterator> (_Iterator) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1206 |
| function_template | std::make_reverse_iterator | reverse_iterator<_Iterator> (_Iterator) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:413 |
| function_template | std::move_iterator::move_iterator<_Iterator> | void (const move_iterator<_Iter> &) | template<typename _Iter> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1036 |
| function_template | std::next | _ForwardIterator (_ForwardIterator, typename iterator_traits<_ForwardIterator>::difference_type) | template<typename _ForwardIterator>; defaults=__n=1 |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_funcs.h:205 |
| function_template | std::operator!= | bool (const istream_iterator<_Tp, _CharT, _Traits, _Dist> &, const istream_iterator<_Tp, _CharT, _Traits, _Dist> &) | template<class _Tp, class _CharT, class _Traits, class _Dist> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:137 |
| function_template | std::operator!= | bool (const istreambuf_iterator<_CharT, _Traits> &, const istreambuf_iterator<_CharT, _Traits> &) | template<typename _CharT, typename _Traits> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:210 |
| function_template | std::operator!= | bool (const move_iterator<_Iterator> &, const move_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1131 |
| function_template | std::operator!= | bool (const move_iterator<_IteratorL> &, const move_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1125 |
| function_template | std::operator!= | bool (const reverse_iterator<_Iterator> &, const reverse_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:304 |
| function_template | std::operator!= | bool (const reverse_iterator<_IteratorL> &, const reverse_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:361 |
| function_template | std::operator+ | move_iterator<_Iterator> (typename move_iterator<_Iterator>::difference_type, const move_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1200 |
| function_template | std::operator+ | reverse_iterator<_Iterator> (typename reverse_iterator<_Iterator>::difference_type, const reverse_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:341 |
| function_template | std::operator- | auto (const move_iterator<_Iterator> &, const move_iterator<_Iterator> &) -> decltype(__x.base() - __y.base()) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1193 |
| function_template | std::operator- | auto (const move_iterator<_IteratorL> &, const move_iterator<_IteratorR> &) -> decltype(__x.base() - __y.base()) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1186 |
| function_template | std::operator- | auto (const reverse_iterator<_Iterator> &, const reverse_iterator<_Iterator> &) -> decltype(__x.base() - __y.base()) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:333 |
| function_template | std::operator- | auto (const reverse_iterator<_IteratorL> &, const reverse_iterator<_IteratorR> &) -> decltype(__y.base() - __x.base()) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:387 |
| function_template | std::operator< | bool (const move_iterator<_Iterator> &, const move_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1143 |
| function_template | std::operator< | bool (const move_iterator<_IteratorL> &, const move_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1137 |
| function_template | std::operator< | bool (const reverse_iterator<_Iterator> &, const reverse_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:298 |
| function_template | std::operator< | bool (const reverse_iterator<_IteratorL> &, const reverse_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:355 |
| function_template | std::operator<= | bool (const move_iterator<_Iterator> &, const move_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1155 |
| function_template | std::operator<= | bool (const move_iterator<_IteratorL> &, const move_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1149 |
| function_template | std::operator<= | bool (const reverse_iterator<_Iterator> &, const reverse_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:316 |
| function_template | std::operator<= | bool (const reverse_iterator<_IteratorL> &, const reverse_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:373 |
| function_template | std::operator== | bool (const istream_iterator<_Tp, _CharT, _Traits, _Dist> &, const istream_iterator<_Tp, _CharT, _Traits, _Dist> &) | template<typename _Tp, typename _CharT, typename _Traits, typename _Dist> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:130 |
| function_template | std::operator== | bool (const istreambuf_iterator<_CharT, _Traits> &, const istreambuf_iterator<_CharT, _Traits> &) | template<typename _CharT, typename _Traits> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:204 |
| function_template | std::operator== | bool (const move_iterator<_Iterator> &, const move_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1119 |
| function_template | std::operator== | bool (const move_iterator<_IteratorL> &, const move_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1113 |
| function_template | std::operator== | bool (const reverse_iterator<_Iterator> &, const reverse_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:292 |
| function_template | std::operator== | bool (const reverse_iterator<_IteratorL> &, const reverse_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:349 |
| function_template | std::operator> | bool (const move_iterator<_Iterator> &, const move_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1167 |
| function_template | std::operator> | bool (const move_iterator<_IteratorL> &, const move_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1161 |
| function_template | std::operator> | bool (const reverse_iterator<_Iterator> &, const reverse_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:310 |
| function_template | std::operator> | bool (const reverse_iterator<_IteratorL> &, const reverse_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:367 |
| function_template | std::operator>= | bool (const move_iterator<_Iterator> &, const move_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1179 |
| function_template | std::operator>= | bool (const move_iterator<_IteratorL> &, const move_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1173 |
| function_template | std::operator>= | bool (const reverse_iterator<_Iterator> &, const reverse_iterator<_Iterator> &) | template<typename _Iterator> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:322 |
| function_template | std::operator>= | bool (const reverse_iterator<_IteratorL> &, const reverse_iterator<_IteratorR> &) | template<typename _IteratorL, typename _IteratorR> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:379 |
| function_template | std::prev | _BidirectionalIterator (_BidirectionalIterator, typename iterator_traits<_BidirectionalIterator>::difference_type) | template<typename _BidirectionalIterator>; defaults=__n=1 |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_funcs.h:217 |
| function_template | std::rbegin | auto (_Container &) -> decltype(__cont.rbegin()) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:138 |
| function_template | std::rbegin | auto (const _Container &) -> decltype(__cont.rbegin()) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:148 |
| function_template | std::rbegin | reverse_iterator<_Tp *> (_Tp (&)[_Nm]) | template<typename _Tp, size_t _Nm> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:178 |
| function_template | std::rbegin | reverse_iterator<const _Tp *> (initializer_list<_Tp>) | template<typename _Tp> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:198 |
| function_template | std::rend | auto (_Container &) -> decltype(__cont.rend()) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:158 |
| function_template | std::rend | auto (const _Container &) -> decltype(__cont.rend()) | template<typename _Container> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:168 |
| function_template | std::rend | reverse_iterator<_Tp *> (_Tp (&)[_Nm]) | template<typename _Tp, size_t _Nm> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:188 |
| function_template | std::rend | reverse_iterator<const _Tp *> (initializer_list<_Tp>) | template<typename _Tp> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/range_access.h:208 |
| function_template | std::reverse_iterator::reverse_iterator<_Iterator> | void (const reverse_iterator<_Iter> &) | template<typename _Iter> |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:140 |
| macro | __cpp_lib_make_reverse_iterator | 201402 |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:406 |
| member_function | std::back_insert_iterator::operator* | back_insert_iterator<_Container> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:500 |
| member_function | std::back_insert_iterator::operator++ | back_insert_iterator<_Container> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:505 |
| member_function | std::back_insert_iterator::operator++ | back_insert_iterator<_Container> (int) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:510 |
| member_function | std::back_insert_iterator::operator= | back_insert_iterator<_Container> &(const typename _Container::value_type &) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:484 |
| member_function | std::back_insert_iterator::operator= | back_insert_iterator<_Container> &(typename _Container::value_type &&) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:491 |
| member_function | std::front_insert_iterator::operator* | front_insert_iterator<_Container> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:591 |
| member_function | std::front_insert_iterator::operator++ | front_insert_iterator<_Container> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:596 |
| member_function | std::front_insert_iterator::operator++ | front_insert_iterator<_Container> (int) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:601 |
| member_function | std::front_insert_iterator::operator= | front_insert_iterator<_Container> &(const typename _Container::value_type &) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:575 |
| member_function | std::front_insert_iterator::operator= | front_insert_iterator<_Container> &(typename _Container::value_type &&) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:582 |
| member_function | std::insert_iterator::operator* | insert_iterator<_Container> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:705 |
| member_function | std::insert_iterator::operator++ | insert_iterator<_Container> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:710 |
| member_function | std::insert_iterator::operator++ | insert_iterator<_Container> &(int) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:715 |
| member_function | std::insert_iterator::operator= | insert_iterator<_Container> &(const typename _Container::value_type &) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:687 |
| member_function | std::insert_iterator::operator= | insert_iterator<_Container> &(typename _Container::value_type &&) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:695 |
| member_function | std::istream_iterator::operator* | const _Tp &() const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:78 |
| member_function | std::istream_iterator::operator++ | istream_iterator<_Tp, _CharT, _Traits, _Dist> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:90 |
| member_function | std::istream_iterator::operator++ | istream_iterator<_Tp, _CharT, _Traits, _Dist> (int) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:100 |
| member_function | std::istream_iterator::operator-> | const _Tp *() const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:87 |
| member_function | std::istreambuf_iterator::equal | bool (const istreambuf_iterator<_CharT, _Traits> &) const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:172 |
| member_function | std::istreambuf_iterator::operator* | char_type () const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:123 |
| member_function | std::istreambuf_iterator::operator++ | istreambuf_iterator<_CharT, _Traits> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:137 |
| member_function | std::istreambuf_iterator::operator++ | istreambuf_iterator<_CharT, _Traits> (int) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:152 |
| member_function | std::move_iterator::base | iterator_type () const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1040 |
| member_function | std::move_iterator::operator* | reference () const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1044 |
| member_function | std::move_iterator::operator+ | move_iterator<_Iterator> (difference_type) const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1082 |
| member_function | std::move_iterator::operator++ | move_iterator<_Iterator> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1052 |
| member_function | std::move_iterator::operator++ | move_iterator<_Iterator> (int) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1059 |
| member_function | std::move_iterator::operator+= | move_iterator<_Iterator> &(difference_type) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1086 |
| member_function | std::move_iterator::operator- | move_iterator<_Iterator> (difference_type) const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1093 |
| member_function | std::move_iterator::operator-- | move_iterator<_Iterator> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1067 |
| member_function | std::move_iterator::operator-- | move_iterator<_Iterator> (int) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1074 |
| member_function | std::move_iterator::operator-= | move_iterator<_Iterator> &(difference_type) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1097 |
| member_function | std::move_iterator::operator-> | pointer () const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1048 |
| member_function | std::move_iterator::operator[] | reference (difference_type) const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1104 |
| member_function | std::ostream_iterator::operator* | ostream_iterator<_Tp, _CharT, _Traits> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:204 |
| member_function | std::ostream_iterator::operator++ | ostream_iterator<_Tp, _CharT, _Traits> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:208 |
| member_function | std::ostream_iterator::operator++ | ostream_iterator<_Tp, _CharT, _Traits> &(int) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:212 |
| member_function | std::ostream_iterator::operator= | ostream_iterator<_Tp, _CharT, _Traits> &(const _Tp &) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:193 |
| member_function | std::ostreambuf_iterator::failed | bool () const noexcept |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:275 |
| member_function | std::ostreambuf_iterator::operator* | ostreambuf_iterator<_CharT, _Traits> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:260 |
| member_function | std::ostreambuf_iterator::operator++ | ostreambuf_iterator<_CharT, _Traits> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:270 |
| member_function | std::ostreambuf_iterator::operator++ | ostreambuf_iterator<_CharT, _Traits> &(int) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:265 |
| member_function | std::ostreambuf_iterator::operator= | ostreambuf_iterator<_CharT, _Traits> &(_CharT) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:250 |
| member_function | std::reverse_iterator::base | iterator_type () const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:147 |
| member_function | std::reverse_iterator::operator* | reference () const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:161 |
| member_function | std::reverse_iterator::operator+ | reverse_iterator<_Iterator> (difference_type) const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:232 |
| member_function | std::reverse_iterator::operator++ | reverse_iterator<_Iterator> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:182 |
| member_function | std::reverse_iterator::operator++ | reverse_iterator<_Iterator> (int) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:194 |
| member_function | std::reverse_iterator::operator+= | reverse_iterator<_Iterator> &(difference_type) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:242 |
| member_function | std::reverse_iterator::operator- | reverse_iterator<_Iterator> (difference_type) const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:254 |
| member_function | std::reverse_iterator::operator-- | reverse_iterator<_Iterator> &() |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:207 |
| member_function | std::reverse_iterator::operator-- | reverse_iterator<_Iterator> (int) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:219 |
| member_function | std::reverse_iterator::operator-= | reverse_iterator<_Iterator> &(difference_type) |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:264 |
| member_function | std::reverse_iterator::operator-> | pointer () const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:173 |
| member_function | std::reverse_iterator::operator[] | reference (difference_type) const |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:276 |
| struct | std::bidirectional_iterator_tag |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:99 |
| struct | std::forward_iterator_tag |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:95 |
| struct | std::input_iterator_tag |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:89 |
| struct | std::output_iterator_tag |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:92 |
| struct | std::random_access_iterator_tag |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:103 |
| type_alias | std::back_insert_iterator::container_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:457 |
| type_alias | std::front_insert_iterator::container_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:549 |
| type_alias | std::insert_iterator::container_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:645 |
| type_alias | std::istream_iterator::char_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:53 |
| type_alias | std::istream_iterator::istream_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:55 |
| type_alias | std::istream_iterator::traits_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:54 |
| type_alias | std::istreambuf_iterator::char_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:64 |
| type_alias | std::istreambuf_iterator::int_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:66 |
| type_alias | std::istreambuf_iterator::istream_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:68 |
| type_alias | std::istreambuf_iterator::streambuf_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:67 |
| type_alias | std::istreambuf_iterator::traits_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:65 |
| type_alias | std::iterator::difference_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:125 |
| type_alias | std::iterator::iterator_category |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:121 |
| type_alias | std::iterator::pointer |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:127 |
| type_alias | std::iterator::reference |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:129 |
| type_alias | std::iterator::value_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:123 |
| type_alias | std::iterator_traits::difference_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:182 |
| type_alias | std::iterator_traits::difference_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:193 |
| type_alias | std::iterator_traits::iterator_category |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:180 |
| type_alias | std::iterator_traits::iterator_category |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:191 |
| type_alias | std::iterator_traits::pointer |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:183 |
| type_alias | std::iterator_traits::pointer |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:194 |
| type_alias | std::iterator_traits::reference |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:184 |
| type_alias | std::iterator_traits::reference |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:195 |
| type_alias | std::iterator_traits::value_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:181 |
| type_alias | std::iterator_traits::value_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator_base_types.h:192 |
| type_alias | std::move_iterator::difference_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1019 |
| type_alias | std::move_iterator::iterator_category |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1017 |
| type_alias | std::move_iterator::iterator_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1016 |
| type_alias | std::move_iterator::pointer |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1021 |
| type_alias | std::move_iterator::reference |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1026 |
| type_alias | std::move_iterator::value_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:1018 |
| type_alias | std::ostream_iterator::char_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:160 |
| type_alias | std::ostream_iterator::ostream_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:162 |
| type_alias | std::ostream_iterator::traits_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stream_iterator.h:161 |
| type_alias | std::ostreambuf_iterator::char_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:223 |
| type_alias | std::ostreambuf_iterator::ostream_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:226 |
| type_alias | std::ostreambuf_iterator::streambuf_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:225 |
| type_alias | std::ostreambuf_iterator::traits_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/streambuf_iterator.h:224 |
| type_alias | std::reverse_iterator::difference_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:111 |
| type_alias | std::reverse_iterator::iterator_type |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:110 |
| type_alias | std::reverse_iterator::pointer |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:112 |
| type_alias | std::reverse_iterator::reference |  |  |  | iterator | third_party/gcc-6.4/include/c++/6/bits/stl_iterator.h:113 |
