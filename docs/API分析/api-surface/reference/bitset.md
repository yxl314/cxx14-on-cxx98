# reference 公开面：bitset

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class | std::bitset::reference |  |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:798 |
| class_partial_specialization | std::hash |  | template<size_t _Nb> |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1561 |
| class_template | std::bitset |  | template<size_t _Nb> |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:747 |
| constructor | std::bitset::bitset<_Nb> | bitset() |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:861 |
| constructor | std::bitset::bitset<_Nb> | bitset(unsigned long long __val) |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:866 |
| constructor | std::bitset::reference::reference | reference(bitset& __b, size_t __pos) |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:809 |
| conversion_function | std::bitset::reference::operator bool | bool () const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:846 |
| destructor | std::bitset::reference::~reference | ~reference() |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:815 |
| function_template | std::bitset::bitset<_Nb> | void (const _CharT *, typename std::basic_string<_CharT>::size_type, _CharT, _CharT) | template<typename _CharT>; defaults=__n=std::basic_string<_CharT>::npos,__one=_CharT('1'),__zero=_CharT('0') |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:938 |
| function_template | std::bitset::bitset<_Nb> | void (const std::basic_string<_CharT, _Traits, _Alloc> &, size_t) | template<class _CharT, class _Traits, class _Alloc>; defaults=__position=0 |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:885 |
| function_template | std::bitset::bitset<_Nb> | void (const std::basic_string<_CharT, _Traits, _Alloc> &, size_t, size_t) | template<class _CharT, class _Traits, class _Alloc> |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:906 |
| function_template | std::bitset::bitset<_Nb> | void (const std::basic_string<_CharT, _Traits, _Alloc> &, size_t, size_t, _CharT, _CharT) | template<class _CharT, class _Traits, class _Alloc>; defaults=__one=_CharT('1') |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:917 |
| function_template | std::bitset::to_string | std::basic_string<_CharT, _Traits, _Alloc> () const | template<class _CharT, class _Traits, class _Alloc> |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1189 |
| function_template | std::bitset::to_string | std::basic_string<_CharT, _Traits, _Alloc> (_CharT, _CharT) const | template<class _CharT, class _Traits, class _Alloc>; defaults=__one=_CharT('1') |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1200 |
| function_template | std::bitset::to_string | std::basic_string<_CharT, _Traits, std::allocator<_CharT>> () const | template<class _CharT, class _Traits> |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1211 |
| function_template | std::bitset::to_string | std::basic_string<_CharT, _Traits, std::allocator<_CharT>> (_CharT, _CharT) const | template<class _CharT, class _Traits>; defaults=__one=_CharT('1') |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1218 |
| function_template | std::bitset::to_string | std::basic_string<_CharT, std::char_traits<_CharT>, std::allocator<_CharT>> () const | template<class _CharT> |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1225 |
| function_template | std::bitset::to_string | std::basic_string<_CharT, std::char_traits<_CharT>, std::allocator<_CharT>> (_CharT, _CharT) const | template<class _CharT>; defaults=__one=_CharT('1') |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1234 |
| function_template | std::operator& | bitset<_Nb> (const bitset<_Nb> &, const bitset<_Nb> &) noexcept | template<size_t _Nb> |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1425 |
| function_template | std::operator<< | std::basic_ostream<_CharT, _Traits> &(std::basic_ostream<_CharT, _Traits> &, const bitset<_Nb> &) | template<class _CharT, class _Traits, size_t _Nb> |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1530 |
| function_template | std::operator>> | std::basic_istream<_CharT, _Traits> &(std::basic_istream<_CharT, _Traits> &, bitset<_Nb> &) | template<class _CharT, class _Traits, size_t _Nb> |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1462 |
| function_template | std::operator^ | bitset<_Nb> (const bitset<_Nb> &, const bitset<_Nb> &) noexcept | template<size_t _Nb> |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1443 |
| function_template | std::operator\| | bitset<_Nb> (const bitset<_Nb> &, const bitset<_Nb> &) noexcept | template<size_t _Nb> |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1434 |
| member_function | std::bitset::all | bool () const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1326 |
| member_function | std::bitset::any | bool () const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1334 |
| member_function | std::bitset::count | size_t () const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1287 |
| member_function | std::bitset::flip | bitset<_Nb> &() noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1115 |
| member_function | std::bitset::flip | bitset<_Nb> &(size_t) |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1128 |
| member_function | std::bitset::none | bool () const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1342 |
| member_function | std::bitset::operator!= | bool (const bitset<_Nb> &) const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1302 |
| member_function | std::bitset::operator&= | bitset<_Nb> &(const bitset<_Nb> &) noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:964 |
| member_function | std::bitset::operator<< | bitset<_Nb> (size_t) const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1348 |
| member_function | std::bitset::operator<<= | bitset<_Nb> &(size_t) noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:993 |
| member_function | std::bitset::operator== | bool (const bitset<_Nb> &) const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1298 |
| member_function | std::bitset::operator>> | bitset<_Nb> (size_t) const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1352 |
| member_function | std::bitset::operator>>= | bitset<_Nb> &(size_t) noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1006 |
| member_function | std::bitset::operator[] | bool (size_t) const |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1159 |
| member_function | std::bitset::operator[] | reference (size_t) |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1155 |
| member_function | std::bitset::operator^= | bitset<_Nb> &(const bitset<_Nb> &) noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:978 |
| member_function | std::bitset::operator\|= | bitset<_Nb> &(const bitset<_Nb> &) noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:971 |
| member_function | std::bitset::operator~ | bitset<_Nb> () const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1136 |
| member_function | std::bitset::reference::flip | reference &() noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:851 |
| member_function | std::bitset::reference::operator= | reference &(bool) noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:820 |
| member_function | std::bitset::reference::operator= | reference &(const reference &) noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:831 |
| member_function | std::bitset::reference::operator~ | bool () const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:842 |
| member_function | std::bitset::reset | bitset<_Nb> &() noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1091 |
| member_function | std::bitset::reset | bitset<_Nb> &(size_t) |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1105 |
| member_function | std::bitset::set | bitset<_Nb> &() noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1067 |
| member_function | std::bitset::set | bitset<_Nb> &(size_t, bool) | defaults=__val=true |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1081 |
| member_function | std::bitset::size | size_t () const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1292 |
| member_function | std::bitset::test | bool (size_t) const |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1313 |
| member_function | std::bitset::to_string | std::basic_string<char, std::char_traits<char>, std::allocator<char>> () const |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1241 |
| member_function | std::bitset::to_string | std::basic_string<char, std::char_traits<char>, std::allocator<char>> (char, char) const | defaults=__one='1' |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1248 |
| member_function | std::bitset::to_ullong | unsigned long long () const |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1175 |
| member_function | std::bitset::to_ulong | unsigned long () const |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1170 |
| member_function | std::hash::operator() | size_t (const std::bitset<0> &) const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1577 |
| member_function | std::hash::operator() | size_t (const std::bitset<_Nb> &) const noexcept |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1565 |
| struct | std::hash |  |  |  | bitset | third_party/gcc-6.4/include/c++/6/bitset:1573 |
