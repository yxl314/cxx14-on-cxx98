# target 公开面：bitset

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class | cxx14::bitset::reference |  |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:771 |
| class_partial_specialization | cxx14::hash |  | template<size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1466 |
| class_template | cxx14::bitset |  | template<size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:732 |
| constructor | cxx14::bitset::bitset<_Nb> | bitset() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:836 |
| constructor | cxx14::bitset::bitset<_Nb> | bitset(detail::uint64_t __val) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:839 |
| conversion_function | cxx14::bitset::reference::operator bool | bool () const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:823 |
| destructor | cxx14::bitset::reference::~reference | ~reference() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:796 |
| function_template | cxx14::bitset::bitset<_Nb> | void (const ::std::basic_string<_CharT, _Traits, _Alloc> &, size_t) | template<class _CharT, class _Traits, class _Alloc>; defaults=__position=0 |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:853 |
| function_template | cxx14::bitset::bitset<_Nb> | void (const ::std::basic_string<_CharT, _Traits, _Alloc> &, size_t, size_t) | template<class _CharT, class _Traits, class _Alloc> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:874 |
| function_template | cxx14::bitset::bitset<_Nb> | void (const ::std::basic_string<_CharT, _Traits, _Alloc> &, size_t, size_t, _CharT, _CharT) | template<class _CharT, class _Traits, class _Alloc>; defaults=__one=_CharT('1') |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:885 |
| function_template | cxx14::bitset::bitset<_Nb> | void (const _CharT *, typename ::std::basic_string<_CharT>::size_type, _CharT, _CharT) | template<typename _CharT>; defaults=__n=::std::basic_string<_CharT>::npos,__one=_CharT('1'),__zero=_CharT('0') |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:905 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, ::std::char_traits<_CharT>, ::std::allocator<_CharT> > () const | template<class _CharT> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1170 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, ::std::char_traits<_CharT>, ::std::allocator<_CharT> > (_CharT, _CharT) const | template<class _CharT>; defaults=__one=_CharT('1') |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1179 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, _Traits, ::std::allocator<_CharT> > () const | template<class _CharT, class _Traits> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1156 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, _Traits, ::std::allocator<_CharT> > (_CharT, _CharT) const | template<class _CharT, class _Traits>; defaults=__one=_CharT('1') |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1163 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, _Traits, _Alloc> () const | template<class _CharT, class _Traits, class _Alloc> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1134 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, _Traits, _Alloc> (_CharT, _CharT) const | template<class _CharT, class _Traits, class _Alloc>; defaults=__one=_CharT('1') |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1145 |
| function_template | cxx14::operator& | bitset<_Nb> (const bitset<_Nb> &, const bitset<_Nb> &) throw() | template<size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1346 |
| function_template | cxx14::operator<< | ::std::basic_ostream<_CharT, _Traits> &(::std::basic_ostream<_CharT, _Traits> &, const bitset<_Nb> &) | template<class _CharT, class _Traits, size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1451 |
| function_template | cxx14::operator>> | ::std::basic_istream<_CharT, _Traits> &(::std::basic_istream<_CharT, _Traits> &, bitset<_Nb> &) | template<class _CharT, class _Traits, size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1383 |
| function_template | cxx14::operator^ | bitset<_Nb> (const bitset<_Nb> &, const bitset<_Nb> &) throw() | template<size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1364 |
| function_template | cxx14::operator\| | bitset<_Nb> (const bitset<_Nb> &, const bitset<_Nb> &) throw() | template<size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1355 |
| member_function | cxx14::bitset::all | bool () const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1264 |
| member_function | cxx14::bitset::any | bool () const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1268 |
| member_function | cxx14::bitset::count | size_t () const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1231 |
| member_function | cxx14::bitset::flip | bitset<_Nb> &() throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1062 |
| member_function | cxx14::bitset::flip | bitset<_Nb> &(size_t) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1075 |
| member_function | cxx14::bitset::none | bool () const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1272 |
| member_function | cxx14::bitset::operator!= | bool (const bitset<_Nb> &) const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1244 |
| member_function | cxx14::bitset::operator&= | bitset<_Nb> &(const bitset<_Nb> &) throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:924 |
| member_function | cxx14::bitset::operator<< | bitset<_Nb> (size_t) const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1277 |
| member_function | cxx14::bitset::operator<<= | bitset<_Nb> &(size_t) throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:947 |
| member_function | cxx14::bitset::operator== | bool (const bitset<_Nb> &) const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1240 |
| member_function | cxx14::bitset::operator>> | bitset<_Nb> (size_t) const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1281 |
| member_function | cxx14::bitset::operator>>= | bitset<_Nb> &(size_t) throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:963 |
| member_function | cxx14::bitset::operator[] | bool (size_t) const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1106 |
| member_function | cxx14::bitset::operator[] | reference (size_t) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1102 |
| member_function | cxx14::bitset::operator^= | bitset<_Nb> &(const bitset<_Nb> &) throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:938 |
| member_function | cxx14::bitset::operator\|= | bitset<_Nb> &(const bitset<_Nb> &) throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:931 |
| member_function | cxx14::bitset::operator~ | bitset<_Nb> () const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1083 |
| member_function | cxx14::bitset::reference::flip | reference &() throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:827 |
| member_function | cxx14::bitset::reference::operator= | reference &(bool) throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:800 |
| member_function | cxx14::bitset::reference::operator= | reference &(const reference &) throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:810 |
| member_function | cxx14::bitset::reference::operator~ | bool () const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:820 |
| member_function | cxx14::bitset::reset | bitset<_Nb> &() throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1041 |
| member_function | cxx14::bitset::reset | bitset<_Nb> &(size_t) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1055 |
| member_function | cxx14::bitset::set | bitset<_Nb> &() throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1020 |
| member_function | cxx14::bitset::set | bitset<_Nb> &(size_t, bool) | defaults=__val=true |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1034 |
| member_function | cxx14::bitset::size | size_t () const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1235 |
| member_function | cxx14::bitset::test | bool (size_t) const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1255 |
| member_function | cxx14::bitset::to_string | ::std::basic_string<char, ::std::char_traits<char>, ::std::allocator<char> > () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1186 |
| member_function | cxx14::bitset::to_string | ::std::basic_string<char, ::std::char_traits<char>, ::std::allocator<char> > (char, char) const | defaults=__one='1' |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1193 |
| member_function | cxx14::bitset::to_ullong | detail::uint64_t () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1121 |
| member_function | cxx14::bitset::to_ulong | unsigned long () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1117 |
| member_function | cxx14::hash::operator() | ::std::size_t (const bitset<0> &) const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1482 |
| member_function | cxx14::hash::operator() | ::std::size_t (const bitset<_Nb> &) const throw() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1470 |
| struct | cxx14::hash |  |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1478 |
