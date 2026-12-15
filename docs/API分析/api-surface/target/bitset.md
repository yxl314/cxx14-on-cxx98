# target 公开面：bitset

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class | cxx14::bitset::reference |  |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:759 |
| class_partial_specialization | cxx14::hash |  | template<size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1446 |
| class_template | cxx14::bitset |  | template<size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:720 |
| constructor | cxx14::bitset::bitset<_Nb> | bitset() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:816 |
| constructor | cxx14::bitset::bitset<_Nb> | bitset(detail::uint64_t __val) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:819 |
| constructor | cxx14::bitset::reference::reference | reference(bitset& __b, size_t __pos) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:770 |
| conversion_function | cxx14::bitset::reference::operator bool | bool () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:803 |
| destructor | cxx14::bitset::reference::~reference | ~reference() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:776 |
| function_template | cxx14::bitset::bitset<_Nb> | void (const ::std::basic_string<_CharT, _Traits, _Alloc> &, size_t) | template<class _CharT, class _Traits, class _Alloc>; defaults=__position=0 |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:833 |
| function_template | cxx14::bitset::bitset<_Nb> | void (const ::std::basic_string<_CharT, _Traits, _Alloc> &, size_t, size_t) | template<class _CharT, class _Traits, class _Alloc> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:854 |
| function_template | cxx14::bitset::bitset<_Nb> | void (const ::std::basic_string<_CharT, _Traits, _Alloc> &, size_t, size_t, _CharT, _CharT) | template<class _CharT, class _Traits, class _Alloc>; defaults=__one=_CharT('1') |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:865 |
| function_template | cxx14::bitset::bitset<_Nb> | void (const _CharT *, typename ::std::basic_string<_CharT>::size_type, _CharT, _CharT) | template<typename _CharT>; defaults=__n=::std::basic_string<_CharT>::npos,__one=_CharT('1'),__zero=_CharT('0') |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:885 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, ::std::char_traits<_CharT>, ::std::allocator<_CharT> > () const | template<class _CharT> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1150 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, ::std::char_traits<_CharT>, ::std::allocator<_CharT> > (_CharT, _CharT) const | template<class _CharT>; defaults=__one=_CharT('1') |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1159 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, _Traits, ::std::allocator<_CharT> > () const | template<class _CharT, class _Traits> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1136 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, _Traits, ::std::allocator<_CharT> > (_CharT, _CharT) const | template<class _CharT, class _Traits>; defaults=__one=_CharT('1') |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1143 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, _Traits, _Alloc> () const | template<class _CharT, class _Traits, class _Alloc> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1114 |
| function_template | cxx14::bitset::to_string | ::std::basic_string<_CharT, _Traits, _Alloc> (_CharT, _CharT) const | template<class _CharT, class _Traits, class _Alloc>; defaults=__one=_CharT('1') |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1125 |
| function_template | cxx14::operator& | bitset<_Nb> (const bitset<_Nb> &, const bitset<_Nb> &) | template<size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1326 |
| function_template | cxx14::operator<< | ::std::basic_ostream<_CharT, _Traits> &(::std::basic_ostream<_CharT, _Traits> &, const bitset<_Nb> &) | template<class _CharT, class _Traits, size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1431 |
| function_template | cxx14::operator>> | ::std::basic_istream<_CharT, _Traits> &(::std::basic_istream<_CharT, _Traits> &, bitset<_Nb> &) | template<class _CharT, class _Traits, size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1363 |
| function_template | cxx14::operator^ | bitset<_Nb> (const bitset<_Nb> &, const bitset<_Nb> &) | template<size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1344 |
| function_template | cxx14::operator\| | bitset<_Nb> (const bitset<_Nb> &, const bitset<_Nb> &) | template<size_t _Nb> |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1335 |
| member_function | cxx14::bitset::all | bool () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1244 |
| member_function | cxx14::bitset::any | bool () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1248 |
| member_function | cxx14::bitset::count | size_t () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1211 |
| member_function | cxx14::bitset::flip | bitset<_Nb> &() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1042 |
| member_function | cxx14::bitset::flip | bitset<_Nb> &(size_t) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1055 |
| member_function | cxx14::bitset::none | bool () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1252 |
| member_function | cxx14::bitset::operator!= | bool (const bitset<_Nb> &) const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1224 |
| member_function | cxx14::bitset::operator&= | bitset<_Nb> &(const bitset<_Nb> &) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:904 |
| member_function | cxx14::bitset::operator<< | bitset<_Nb> (size_t) const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1257 |
| member_function | cxx14::bitset::operator<<= | bitset<_Nb> &(size_t) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:927 |
| member_function | cxx14::bitset::operator== | bool (const bitset<_Nb> &) const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1220 |
| member_function | cxx14::bitset::operator>> | bitset<_Nb> (size_t) const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1261 |
| member_function | cxx14::bitset::operator>>= | bitset<_Nb> &(size_t) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:943 |
| member_function | cxx14::bitset::operator[] | bool (size_t) const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1086 |
| member_function | cxx14::bitset::operator[] | reference (size_t) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1082 |
| member_function | cxx14::bitset::operator^= | bitset<_Nb> &(const bitset<_Nb> &) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:918 |
| member_function | cxx14::bitset::operator\|= | bitset<_Nb> &(const bitset<_Nb> &) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:911 |
| member_function | cxx14::bitset::operator~ | bitset<_Nb> () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1063 |
| member_function | cxx14::bitset::reference::flip | reference &() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:807 |
| member_function | cxx14::bitset::reference::operator= | reference &(bool) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:780 |
| member_function | cxx14::bitset::reference::operator= | reference &(const reference &) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:790 |
| member_function | cxx14::bitset::reference::operator~ | bool () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:800 |
| member_function | cxx14::bitset::reset | bitset<_Nb> &() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1021 |
| member_function | cxx14::bitset::reset | bitset<_Nb> &(size_t) |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1035 |
| member_function | cxx14::bitset::set | bitset<_Nb> &() |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1000 |
| member_function | cxx14::bitset::set | bitset<_Nb> &(size_t, bool) | defaults=__val=true |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1014 |
| member_function | cxx14::bitset::size | size_t () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1215 |
| member_function | cxx14::bitset::test | bool (size_t) const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1235 |
| member_function | cxx14::bitset::to_string | ::std::basic_string<char, ::std::char_traits<char>, ::std::allocator<char> > () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1166 |
| member_function | cxx14::bitset::to_string | ::std::basic_string<char, ::std::char_traits<char>, ::std::allocator<char> > (char, char) const | defaults=__one='1' |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1173 |
| member_function | cxx14::bitset::to_ullong | detail::uint64_t () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1101 |
| member_function | cxx14::bitset::to_ulong | unsigned long () const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1097 |
| member_function | cxx14::hash::operator() | ::std::size_t (const bitset<0> &) const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1462 |
| member_function | cxx14::hash::operator() | ::std::size_t (const bitset<_Nb> &) const |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1450 |
| struct | cxx14::hash |  |  |  | cxx14/bitset/bitset.hpp | include/cxx14/bitset/bitset.hpp:1458 |
