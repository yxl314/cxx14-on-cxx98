/* ===========================================================================
 * 无序关联容器 oracle 双标准差分 —— std:: 参考侧（C++14 编译）。
 * =========================================================================== */
#include <cstddef>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "unordered_contract_cases.hpp"

namespace
{

typedef std::unordered_map<int, int> UMapII;
typedef std::unordered_multimap<int, int> UMultiMapII;
typedef std::unordered_set<int> USetI;
typedef std::unordered_multiset<int> UMultiSetI;

int c_u_size3()
{
  UMapII m;
  m.insert(UMapII::value_type(1, 10));
  m.insert(UMapII::value_type(2, 20));
  m.insert(UMapII::value_type(3, 30));
  return (int)m.size();
}
int c_u_find_hit_value()
{
  UMapII m;
  m.insert(UMapII::value_type(5, 50));
  return m.find(5)->second;
}
int c_u_count_miss()
{
  UMapII m;
  m.insert(UMapII::value_type(5, 50));
  return (int)m.count(6);
}
int c_u_erase_key()
{
  UMapII m;
  m.insert(UMapII::value_type(1, 10));
  m.insert(UMapII::value_type(2, 20));
  return (int)m.erase(1);
}
int c_u_equal_range_len()
{
  UMapII m;
  m.insert(UMapII::value_type(7, 70));
  std::pair<UMapII::iterator, UMapII::iterator> r = m.equal_range(7);
  int n = 0;
  for (UMapII::iterator it = r.first; it != r.second; ++it)
    ++n;
  return n;
}
int c_u_cmp_eq()
{
  UMapII a, b;
  a.insert(UMapII::value_type(1, 10));
  b.insert(UMapII::value_type(1, 10));
  return (a == b) ? 1 : 0;
}
int c_u_cmp_ne()
{
  UMapII a, b;
  a.insert(UMapII::value_type(1, 10));
  a.insert(UMapII::value_type(2, 20));
  b.insert(UMapII::value_type(1, 10));
  return (a != b) ? 1 : 0;
}
int c_u_cmp_same_size_diff()
{
  UMapII a, b;
  a.insert(UMapII::value_type(1, 10));
  a.insert(UMapII::value_type(2, 20));
  b.insert(UMapII::value_type(1, 10));
  b.insert(UMapII::value_type(3, 20));
  return (a == b) ? 1 : 0;
}
int c_u_subscript_assign()
{
  UMapII m;
  m[9] = 90;
  return m[9];
}
int c_u_copy_eq()
{
  UMapII a;
  a.insert(UMapII::value_type(1, 10));
  UMapII b(a);
  return (a == b) ? 1 : 0;
}
int c_u_assign_eq()
{
  UMapII a;
  a.insert(UMapII::value_type(1, 10));
  UMapII b;
  b.insert(UMapII::value_type(9, 90));
  b = a;
  return (b == a) ? 1 : 0;
}
int c_u_swap_sizes()
{
  UMapII a, b;
  a.insert(UMapII::value_type(1, 10));
  b.insert(UMapII::value_type(2, 20));
  b.insert(UMapII::value_type(3, 30));
  a.swap(b);
  return (int)(a.size() * 10 + b.size());
}
int c_u_range_insert_size()
{
  UMapII::value_type arr[3] = { UMapII::value_type(1, 1),
                                UMapII::value_type(2, 2),
                                UMapII::value_type(3, 3) };
  UMapII m;
  m.insert(arr, arr + 3);
  return (int)m.size();
}
int c_u_multi_count()
{
  UMultiMapII m;
  m.insert(UMultiMapII::value_type(1, 10));
  m.insert(UMultiMapII::value_type(1, 11));
  m.insert(UMultiMapII::value_type(1, 12));
  return (int)m.count(1);
}
int c_u_multi_equal_range_len()
{
  UMultiMapII m;
  m.insert(UMultiMapII::value_type(1, 10));
  m.insert(UMultiMapII::value_type(1, 11));
  std::pair<UMultiMapII::iterator, UMultiMapII::iterator> r =
      m.equal_range(1);
  int n = 0;
  for (UMultiMapII::iterator it = r.first; it != r.second; ++it)
    ++n;
  return n;
}
int c_u_multi_cmp_ne()
{
  UMultiMapII a, b;
  a.insert(UMultiMapII::value_type(1, 10));
  a.insert(UMultiMapII::value_type(1, 11));
  b.insert(UMultiMapII::value_type(1, 10));
  return (a != b) ? 1 : 0;
}
int c_u_multi_erase_key()
{
  UMultiMapII m;
  m.insert(UMultiMapII::value_type(1, 10));
  m.insert(UMultiMapII::value_type(1, 11));
  m.insert(UMultiMapII::value_type(2, 20));
  return (int)m.erase(1);
}
int c_u_set_size_unique()
{
  USetI s;
  s.insert(1);
  s.insert(1);
  s.insert(2);
  return (int)s.size();
}
int c_u_set_count()
{
  USetI s;
  s.insert(3);
  return (int)s.count(3);
}
int c_u_set_dup_insert()
{
  USetI s;
  s.insert(1);
  return s.insert(1).second ? 1 : 0;
}
int c_u_set_cmp_eq()
{
  USetI a, b;
  a.insert(1);
  a.insert(2);
  b.insert(2);
  b.insert(1);
  return (a == b) ? 1 : 0;
}
int c_u_set_cmp_ne()
{
  USetI a, b;
  a.insert(1);
  a.insert(2);
  b.insert(1);
  b.insert(3);
  return (a != b) ? 1 : 0;
}
int c_u_mset_count()
{
  UMultiSetI s;
  s.insert(1);
  s.insert(1);
  s.insert(1);
  s.insert(2);
  return (int)s.count(1);
}
int c_u_mset_cmp_ne()
{
  UMultiSetI a, b;
  a.insert(1);
  a.insert(1);
  b.insert(1);
  return (a != b) ? 1 : 0;
}
int c_u_bucket_sizes_sum()
{
  UMapII m;
  for (int i = 0; i < 25; ++i)
    m.insert(UMapII::value_type(i, i));
  std::size_t sum = 0;
  for (UMapII::size_type b = 0; b < m.bucket_count(); ++b)
    sum += m.bucket_size(b);
  return sum == m.size() ? 1 : 0;
}
int c_u_local_iter_sum()
{
  UMapII m;
  for (int i = 0; i < 25; ++i)
    m.insert(UMapII::value_type(i, i));
  std::size_t n = 0;
  for (UMapII::size_type b = 0; b < m.bucket_count(); ++b)
    for (UMapII::local_iterator it = m.begin(b); it != m.end(b); ++it)
      ++n;
  return n == m.size() ? 1 : 0;
}
int c_u_load_factor_ok()
{
  UMapII m;
  for (int i = 0; i < 60; ++i)
    m.insert(UMapII::value_type(i, i));
  return m.load_factor() <= m.max_load_factor() ? 1 : 0;
}
int c_u_reserve_invariant()
{
  UMapII m;
  m.reserve(300);
  return m.bucket_count() >=
                 (std::size_t)(300 / m.max_load_factor())
             ? 1
             : 0;
}
int c_u_clear_size()
{
  UMapII m;
  m.insert(UMapII::value_type(1, 10));
  m.clear();
  return (int)m.size();
}
int c_u_empty()
{
  UMapII m;
  return m.empty() ? 1 : 0;
}
int c_u_key_eq_true()
{
  UMapII m;
  return m.key_eq()(5, 5) ? 1 : 0;
}
int c_u_hash_consistent()
{
  UMapII m;
  return m.hash_function()(7) == m.hash_function()(7) ? 1 : 0;
}
int c_u_const_find()
{
  UMapII m;
  m.insert(UMapII::value_type(4, 40));
  const UMapII &cm = m;
  UMapII::const_iterator it = cm.find(4);
  return it != cm.end() ? it->second : -1;
}
int c_u_multi_total()
{
  UMultiSetI s;
  s.insert(1);
  s.insert(1);
  s.insert(2);
  s.insert(3);
  s.insert(3);
  s.insert(3);
  int n = 0;
  for (UMultiSetI::iterator it = s.begin(); it != s.end(); ++it)
    ++n;
  return n;
}
int c_u_tag_move_size()
{
  UMapII src;
  src.insert(UMapII::value_type(1, 10));
  src.insert(UMapII::value_type(2, 20));
  UMapII dst(std::move(src));
  return (int)dst.size();
}

#define TT_UNORDERED_STD_CASE(name) { #name, c_##name() },
static const TT_UNORDERED_CASE tt_cases[] = {
    TT_UNORDERED_STD_CASE(u_size3)
    TT_UNORDERED_STD_CASE(u_find_hit_value)
    TT_UNORDERED_STD_CASE(u_count_miss)
    TT_UNORDERED_STD_CASE(u_erase_key)
    TT_UNORDERED_STD_CASE(u_equal_range_len)
    TT_UNORDERED_STD_CASE(u_cmp_eq)
    TT_UNORDERED_STD_CASE(u_cmp_ne)
    TT_UNORDERED_STD_CASE(u_cmp_same_size_diff)
    TT_UNORDERED_STD_CASE(u_subscript_assign)
    TT_UNORDERED_STD_CASE(u_copy_eq)
    TT_UNORDERED_STD_CASE(u_assign_eq)
    TT_UNORDERED_STD_CASE(u_swap_sizes)
    TT_UNORDERED_STD_CASE(u_range_insert_size)
    TT_UNORDERED_STD_CASE(u_multi_count)
    TT_UNORDERED_STD_CASE(u_multi_equal_range_len)
    TT_UNORDERED_STD_CASE(u_multi_cmp_ne)
    TT_UNORDERED_STD_CASE(u_multi_erase_key)
    TT_UNORDERED_STD_CASE(u_set_size_unique)
    TT_UNORDERED_STD_CASE(u_set_count)
    TT_UNORDERED_STD_CASE(u_set_dup_insert)
    TT_UNORDERED_STD_CASE(u_set_cmp_eq)
    TT_UNORDERED_STD_CASE(u_set_cmp_ne)
    TT_UNORDERED_STD_CASE(u_mset_count)
    TT_UNORDERED_STD_CASE(u_mset_cmp_ne)
    TT_UNORDERED_STD_CASE(u_bucket_sizes_sum)
    TT_UNORDERED_STD_CASE(u_local_iter_sum)
    TT_UNORDERED_STD_CASE(u_load_factor_ok)
    TT_UNORDERED_STD_CASE(u_reserve_invariant)
    TT_UNORDERED_STD_CASE(u_clear_size)
    TT_UNORDERED_STD_CASE(u_empty)
    TT_UNORDERED_STD_CASE(u_key_eq_true)
    TT_UNORDERED_STD_CASE(u_hash_consistent)
    TT_UNORDERED_STD_CASE(u_const_find)
    TT_UNORDERED_STD_CASE(u_multi_total)
    TT_UNORDERED_STD_CASE(u_tag_move_size)
};
#undef TT_UNORDERED_STD_CASE

const int tt_count = (int)(sizeof(tt_cases) / sizeof(tt_cases[0]));

} // namespace

extern "C" const TT_UNORDERED_CASE *tt_unordered_std_cases(void)
{
  return tt_cases;
}

extern "C" int tt_unordered_std_count(void)
{
  return tt_count;
}
