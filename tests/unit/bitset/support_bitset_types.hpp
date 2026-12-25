#ifndef CXX14_TESTS_BITSET_SUPPORT_TYPES_HPP
#define CXX14_TESTS_BITSET_SUPPORT_TYPES_HPP

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstdint.hpp>

#include <climits>
#include <cstddef>
#include <stdexcept>
#include <string>

namespace bstest
{

typedef ::cxx14::uint64_t u64_t;

typedef ::std::string string;
typedef ::std::wstring wstring;
typedef ::std::out_of_range out_of_range;
typedef ::std::invalid_argument invalid_argument;
typedef ::std::overflow_error overflow_error;
typedef ::std::logic_error logic_error;

inline string text(const char *s) { return string(s); }
inline wstring wtext(const wchar_t *s) { return wstring(s); }
inline string text(::std::size_t n, char c) { return string(n, c); }
inline wstring wtext(::std::size_t n, wchar_t c) { return wstring(n, c); }

template <typename Ch, typename B>
inline ::std::basic_string<Ch> to_text(const B &b)
{
  return b.template to_string<Ch, ::std::char_traits<Ch>, ::std::allocator<Ch> >();
}

template <typename Ch, typename B>
inline ::std::basic_string<Ch> to_text(const B &b, Ch zero, Ch one)
{
  return b.template to_string<Ch, ::std::char_traits<Ch>, ::std::allocator<Ch> >(zero, one);
}

template <typename Ch, typename B>
inline ::std::basic_string<Ch> to_text(const B &b, Ch zero)
{
  return b.template to_string<Ch, ::std::char_traits<Ch>, ::std::allocator<Ch> >(zero);
}

inline u64_t mk64(unsigned long hi, unsigned long lo)
{
  return (u64_t(hi) << 32) | u64_t(lo);
}

inline std::size_t ulong_bits()
{
  return sizeof(unsigned long) * CHAR_BIT;
}

inline unsigned long u64_hi(u64_t v)
{
  return static_cast<unsigned long>(v >> 32);
}

inline unsigned long u64_lo(u64_t v)
{
  return static_cast<unsigned long>(v & u64_t(0xFFFFFFFFUL));
}

}

#endif
