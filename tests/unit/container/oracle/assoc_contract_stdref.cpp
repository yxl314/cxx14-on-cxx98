/* ===========================================================================
 * 关联容器 oracle 双标准差分 —— std:: 参考侧（C++14 编译）。
 *
 * 与 assoc_contract_test.cpp（cxx14::，C++98 编译）用同一张场景表（名字相同、
 * 求值表达式各自实现），运行期逐项比对 {name, value}。
 * =========================================================================== */
#include <map>
#include <set>
#include <stdexcept>
#include <utility>

#include "assoc_contract_cases.hpp"

namespace
{

typedef std::map<int, int> MapII;
typedef std::multimap<int, int> MultiMapII;
typedef std::set<int> SetI;
typedef std::multiset<int> MultiSetI;

int c_map_size3()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(2, 20));
  m.insert(MapII::value_type(3, 30));
  return (int)m.size();
}
int c_map_dup_insert_bool()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  return m.insert(MapII::value_type(1, 99)).second ? 1 : 0;
}
int c_map_count_hit()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(2, 20));
  return (int)m.count(2);
}
int c_map_count_miss()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  return (int)m.count(9);
}
int c_map_subscript_default()
{
  MapII m;
  return m[7];
}
int c_map_subscript_assign()
{
  MapII m;
  m[7] = 42;
  return m[7];
}
int c_map_at_valid()
{
  MapII m;
  m.insert(MapII::value_type(4, 40));
  return m.at(4);
}
int c_map_at_throw()
{
  MapII m;
  try
  {
    (void)m.at(8);
  }
  catch (std::out_of_range &)
  {
    return 1;
  }
  catch (...)
  {
    return -1;
  }
  return 0;
}
int c_map_erase_key_ret()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(2, 20));
  return (int)m.erase(1);
}
int c_map_erase_iter_next_key()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(2, 20));
  MapII::iterator it = m.erase(m.begin());
  return it == m.end() ? -1 : it->first;
}
int c_map_lower_bound_key()
{
  MapII m;
  for (int i = 0; i < 10; i += 2)
    m.insert(MapII::value_type(i, i));
  MapII::iterator it = m.lower_bound(5);
  return it == m.end() ? -1 : it->first;
}
int c_map_upper_bound_key()
{
  MapII m;
  for (int i = 0; i < 10; i += 2)
    m.insert(MapII::value_type(i, i));
  MapII::iterator it = m.upper_bound(4);
  return it == m.end() ? -1 : it->first;
}
int c_map_equal_range_len()
{
  MapII m;
  for (int i = 0; i < 10; i += 2)
    m.insert(MapII::value_type(i, i));
  std::pair<MapII::iterator, MapII::iterator> r = m.equal_range(4);
  int n = 0;
  for (MapII::iterator it = r.first; it != r.second; ++it)
    ++n;
  return n;
}
int c_map_cmp_eq()
{
  MapII a, b;
  a.insert(MapII::value_type(1, 10));
  b.insert(MapII::value_type(1, 10));
  return (a == b) ? 1 : 0;
}
int c_map_cmp_ne()
{
  MapII a, b;
  a.insert(MapII::value_type(1, 10));
  a.insert(MapII::value_type(2, 20));
  b.insert(MapII::value_type(1, 10));
  return (a != b) ? 1 : 0;
}
int c_map_cmp_lt()
{
  MapII a, b;
  a.insert(MapII::value_type(1, 10));
  b.insert(MapII::value_type(1, 11));
  return (a < b) ? 1 : 0;
}
int c_map_copy_eq()
{
  MapII a;
  a.insert(MapII::value_type(1, 10));
  MapII b(a);
  return (a == b) ? 1 : 0;
}
int c_map_assign_eq()
{
  MapII a;
  a.insert(MapII::value_type(1, 10));
  MapII b;
  b.insert(MapII::value_type(9, 90));
  b = a;
  return (b == a && b.size() == 1) ? 1 : 0;
}
int c_map_swap_sizes()
{
  MapII a;
  a.insert(MapII::value_type(1, 10));
  MapII b;
  b.insert(MapII::value_type(2, 20));
  b.insert(MapII::value_type(3, 30));
  a.swap(b);
  return (int)(a.size() * 10 + b.size());
}
int c_map_range_insert_size()
{
  MapII::value_type arr[3] = { MapII::value_type(1, 1),
                               MapII::value_type(2, 2),
                               MapII::value_type(3, 3) };
  MapII m;
  m.insert(arr, arr + 3);
  return (int)m.size();
}
int c_map_tag_move_size()
{
  MapII src;
  src.insert(MapII::value_type(1, 10));
  src.insert(MapII::value_type(2, 20));
  MapII dst(std::move(src));
  return (int)dst.size();
}
int c_map_first_key()
{
  MapII m;
  m.insert(MapII::value_type(5, 50));
  m.insert(MapII::value_type(1, 10));
  return m.begin()->first;
}
int c_map_last_key()
{
  MapII m;
  m.insert(MapII::value_type(5, 50));
  m.insert(MapII::value_type(1, 10));
  return m.rbegin()->first;
}
int c_map_reverse_sum()
{
  MapII m;
  for (int i = 1; i <= 4; ++i)
    m.insert(MapII::value_type(i, i));
  int s = 0;
  for (MapII::reverse_iterator it = m.rbegin(); it != m.rend(); ++it)
    s += it->first;
  return s;
}
int c_map_hint_insert_size()
{
  MapII m;
  for (int i = 0; i < 10; ++i)
    m.insert(MapII::value_type(i * 2, i));
  m.insert(m.find(6), MapII::value_type(5, 5));
  return (int)m.size();
}
int c_map_emplace_hint_size()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(3, 30));
  m.emplace_hint(m.find(3), 2, 20);
  return (int)m.size();
}
int c_map_value_type_second()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  return m.begin()->second;
}
int c_map_clear_size()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.clear();
  return (int)m.size();
}
int c_map_empty_size()
{
  MapII m;
  return m.empty() ? 1 : 0;
}
int c_mmap_count_dup()
{
  MultiMapII m;
  m.insert(MultiMapII::value_type(1, 10));
  m.insert(MultiMapII::value_type(1, 11));
  m.insert(MultiMapII::value_type(1, 12));
  return (int)m.count(1);
}
int c_mmap_equal_range_len()
{
  MultiMapII m;
  m.insert(MultiMapII::value_type(1, 10));
  m.insert(MultiMapII::value_type(1, 11));
  std::pair<MultiMapII::iterator, MultiMapII::iterator> r = m.equal_range(1);
  int n = 0;
  for (MultiMapII::iterator it = r.first; it != r.second; ++it)
    ++n;
  return n;
}
int c_mmap_erase_key_ret()
{
  MultiMapII m;
  m.insert(MultiMapII::value_type(1, 10));
  m.insert(MultiMapII::value_type(2, 20));
  m.insert(MultiMapII::value_type(2, 21));
  return (int)m.erase(2);
}
int c_mmap_cmp_eq()
{
  MultiMapII a, b;
  a.insert(MultiMapII::value_type(1, 10));
  a.insert(MultiMapII::value_type(1, 11));
  b = a;
  return (a == b) ? 1 : 0;
}
int c_mmap_cmp_ne()
{
  MultiMapII a, b;
  a.insert(MultiMapII::value_type(1, 10));
  a.insert(MultiMapII::value_type(1, 11));
  b.insert(MultiMapII::value_type(1, 10));
  return (a != b) ? 1 : 0;
}
int c_set_size_unique()
{
  SetI s;
  s.insert(1);
  s.insert(1);
  s.insert(2);
  return (int)s.size();
}
int c_set_dup_insert()
{
  SetI s;
  s.insert(1);
  return s.insert(1).second ? 1 : 0;
}
int c_set_count()
{
  SetI s;
  s.insert(3);
  return (int)s.count(3);
}
int c_set_erase_cbegin_next()
{
  SetI s;
  s.insert(1);
  s.insert(2);
  SetI::iterator it = s.erase(s.begin());
  return it == s.end() ? -1 : *it;
}
int c_set_cmp_lt()
{
  SetI a, b;
  a.insert(1);
  b.insert(2);
  return (a < b) ? 1 : 0;
}
int c_set_swap()
{
  SetI a, b;
  a.insert(1);
  b.insert(2);
  b.insert(3);
  a.swap(b);
  return (int)(a.size() * 10 + b.size());
}
int c_mset_count_dup()
{
  MultiSetI s;
  s.insert(1);
  s.insert(1);
  s.insert(1);
  s.insert(2);
  return (int)s.count(1);
}
int c_mset_cmp_ne()
{
  MultiSetI a, b;
  a.insert(1);
  a.insert(1);
  b.insert(1);
  return (a != b) ? 1 : 0;
}
int c_mset_erase_key_ret()
{
  MultiSetI s;
  s.insert(1);
  s.insert(1);
  s.insert(2);
  return (int)s.erase(1);
}
int c_map_key_comp_lt()
{
  MapII m;
  return m.key_comp()(1, 2) ? 1 : 0;
}
int c_map_value_comp_lt()
{
  MapII m;
  return m.value_comp()(MapII::value_type(1, 2),
                        MapII::value_type(1, 3))
             ? 1
             : 0;
}
int c_map_wrong_value_eq()
{
  MapII a, b;
  a.insert(MapII::value_type(1, 10));
  b.insert(MapII::value_type(1, 11));
  return (a == b) ? 1 : 0;
}
int c_map_insert_dup_size()
{
  MapII m;
  m.insert(MapII::value_type(1, 10));
  m.insert(MapII::value_type(1, 99));
  return (int)m.size();
}

#define TT_ASSOC_STD_CASE(name) { #name, c_##name() },
static const TT_ASSOC_CASE tt_cases[] = {
    TT_ASSOC_STD_CASE(map_size3)
    TT_ASSOC_STD_CASE(map_dup_insert_bool)
    TT_ASSOC_STD_CASE(map_count_hit)
    TT_ASSOC_STD_CASE(map_count_miss)
    TT_ASSOC_STD_CASE(map_subscript_default)
    TT_ASSOC_STD_CASE(map_subscript_assign)
    TT_ASSOC_STD_CASE(map_at_valid)
    TT_ASSOC_STD_CASE(map_at_throw)
    TT_ASSOC_STD_CASE(map_erase_key_ret)
    TT_ASSOC_STD_CASE(map_erase_iter_next_key)
    TT_ASSOC_STD_CASE(map_lower_bound_key)
    TT_ASSOC_STD_CASE(map_upper_bound_key)
    TT_ASSOC_STD_CASE(map_equal_range_len)
    TT_ASSOC_STD_CASE(map_cmp_eq)
    TT_ASSOC_STD_CASE(map_cmp_ne)
    TT_ASSOC_STD_CASE(map_cmp_lt)
    TT_ASSOC_STD_CASE(map_copy_eq)
    TT_ASSOC_STD_CASE(map_assign_eq)
    TT_ASSOC_STD_CASE(map_swap_sizes)
    TT_ASSOC_STD_CASE(map_range_insert_size)
    TT_ASSOC_STD_CASE(map_tag_move_size)
    TT_ASSOC_STD_CASE(map_first_key)
    TT_ASSOC_STD_CASE(map_last_key)
    TT_ASSOC_STD_CASE(map_reverse_sum)
    TT_ASSOC_STD_CASE(map_hint_insert_size)
    TT_ASSOC_STD_CASE(map_emplace_hint_size)
    TT_ASSOC_STD_CASE(map_value_type_second)
    TT_ASSOC_STD_CASE(map_clear_size)
    TT_ASSOC_STD_CASE(map_empty_size)
    TT_ASSOC_STD_CASE(mmap_count_dup)
    TT_ASSOC_STD_CASE(mmap_equal_range_len)
    TT_ASSOC_STD_CASE(mmap_erase_key_ret)
    TT_ASSOC_STD_CASE(mmap_cmp_eq)
    TT_ASSOC_STD_CASE(mmap_cmp_ne)
    TT_ASSOC_STD_CASE(set_size_unique)
    TT_ASSOC_STD_CASE(set_dup_insert)
    TT_ASSOC_STD_CASE(set_count)
    TT_ASSOC_STD_CASE(set_erase_cbegin_next)
    TT_ASSOC_STD_CASE(set_cmp_lt)
    TT_ASSOC_STD_CASE(set_swap)
    TT_ASSOC_STD_CASE(mset_count_dup)
    TT_ASSOC_STD_CASE(mset_cmp_ne)
    TT_ASSOC_STD_CASE(mset_erase_key_ret)
    TT_ASSOC_STD_CASE(map_key_comp_lt)
    TT_ASSOC_STD_CASE(map_value_comp_lt)
    TT_ASSOC_STD_CASE(map_wrong_value_eq)
    TT_ASSOC_STD_CASE(map_insert_dup_size)
};
#undef TT_ASSOC_STD_CASE

const int tt_count = (int)(sizeof(tt_cases) / sizeof(tt_cases[0]));

} // namespace

extern "C" const TT_ASSOC_CASE *tt_assoc_std_cases(void)
{
  return tt_cases;
}

extern "C" int tt_assoc_std_count(void)
{
  return tt_count;
}
