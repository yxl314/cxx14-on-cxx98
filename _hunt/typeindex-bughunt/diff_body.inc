// 由 diff_typeindex.cpp 以「CT + FN」包含两次：cxx14 侧 / std 侧同体。
#define TI_N 10
struct OBS
{
  int eq[TI_N][TI_N];
  int lt[TI_N][TI_N];
  int le[TI_N][TI_N];
  int rank[TI_N];
  int order[TI_N];
  unsigned long long hash_vals[TI_N];
  int name_ok;
  int copy_ok;
  int hash_eq_violations;
  int functor_violations;
  int distinct_hash_collisions;
  int unordered_failures;
  int set_failures;
  int sorted_failures;
  int sizeof_ti;
};

static const std::type_info* const* TIS()
{
  static const std::type_info* t[TI_N] = {
    &typeid(int), &typeid(double), &typeid(unsigned long),
    &typeid(void*), &typeid(ti_hunt::alpha), &typeid(ti_hunt::beta),
    &typeid(ti_hunt::box3), &typeid(ti_hunt::box6),
    &typeid(ti_hunt::very_long_type_name_for_hash_coverage_abcdefghijklmnopqrstuvwxyz_0123456789),
    &typeid(ti_hunt::color)
  };
  return t;
}

static void FN(OBS& o)
{
  const std::type_info* const* t = TIS();
  std::memset(&o, 0, sizeof(o));
  std::vector<CT::type_index> v;
  for (int i = 0; i < TI_N; ++i) v.push_back(CT::type_index(*t[i]));
  CT::hash<CT::type_index> h;

  o.name_ok = 1;
  for (int i = 0; i < TI_N; ++i)
  {
    if (std::strcmp(v[i].name(), t[i]->name()) != 0) o.name_ok = 0;
    o.hash_vals[i] = (unsigned long long)v[i].hash_code();
  }
  // 拷贝/赋值
  {
    CT::type_index a(*t[0]);
    CT::type_index b(a);
    CT::type_index c(*t[1]);
    c = b;
    o.copy_ok = (a == c && a.hash_code() == c.hash_code()) ? 1 : 0;
  }
  for (int i = 0; i < TI_N; ++i)
    for (int j = 0; j < TI_N; ++j)
    {
      o.eq[i][j] = (v[i] == v[j]) ? 1 : 0;
      o.lt[i][j] = (v[i] < v[j]) ? 1 : 0;
      o.le[i][j] = (v[i] <= v[j]) ? 1 : 0;
      if (o.eq[i][j] && v[i].hash_code() != v[j].hash_code()) ++o.hash_eq_violations;
      if (v[i] < v[j] && !(v[j] > v[i])) ++o.sorted_failures;
    }
  for (int i = 0; i < TI_N; ++i)
  {
    o.rank[i] = 0;
    for (int j = 0; j < TI_N; ++j) if (v[j] < v[i]) ++o.rank[i];
    if (h(v[i]) != v[i].hash_code()) ++o.functor_violations;
  }
  for (int i = 0; i < TI_N; ++i)
    for (int j = i + 1; j < TI_N; ++j)
      if (!o.eq[i][j] && v[i].hash_code() == v[j].hash_code()) ++o.distinct_hash_collisions;

  // 有序排列（按 rank 还原 order[i] = 排名第 i 的元素索引）
  for (int i = 0; i < TI_N; ++i) o.order[o.rank[i]] = i;

  // 无序/有序容器
  CT::unordered_map<CT::type_index, int> um;
  for (int i = 0; i < TI_N; ++i) um[v[i]] = i;
  if ((int)um.size() != TI_N) ++o.unordered_failures;
  for (int i = 0; i < TI_N; ++i)
    if (um.find(v[i]) == um.end() || um[v[i]] != i) ++o.unordered_failures;
  CT::unordered_set<CT::type_index> us;
  for (int i = 0; i < TI_N; ++i) us.insert(v[i]);
  if ((int)us.size() != TI_N) ++o.unordered_failures;
  CT::set<CT::type_index> s;
  for (int i = 0; i < TI_N; ++i) s.insert(v[i]);
  if ((int)s.size() != TI_N) ++o.set_failures;
  for (int i = 0; i < TI_N; ++i) if (s.count(v[i]) != 1) ++o.set_failures;

  o.sizeof_ti = (int)sizeof(CT::type_index);
}
