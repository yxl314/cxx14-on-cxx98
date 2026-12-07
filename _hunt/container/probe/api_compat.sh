#!/usr/bin/env bash
# api_compat.sh —— C++14 容器 API 返回类型/签名兼容性矩阵
#
# 对每个 snippet：分别用「std C++14」与「cxx14 C++98」编译，记录 OK/FAIL。
# snippet 用 NS:: 抽象命名空间（ref: NS=std；cc: NS=cxx14）。
# std 侧全部 OK 作为 snippet 合法性对照；cc 侧 FAIL 的条目即 C++14 源码
# 兼容缺口（需人工判断是否已登记为 B/C 类边界）。
#
# 用法：bash api_compat.sh <repo根> [输出文件]
set -u
REPO="${1:?repo}"
OUT="${2:-api_compat.txt}"
INC="$REPO/include"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
: > "$OUT"

WRAP_HEAD='#include <cstdio>
#include <cstddef>
#ifdef USE_CXX14
#include <cxx14/cxx14.hpp>
namespace NS = cxx14;
#else
#include <vector>
#include <deque>
#include <list>
#include <forward_list>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <utility>
namespace NS = std;
#endif
'

emit() { # name body
  local name="$1" body="$2"
  { printf '%s\n' "$WRAP_HEAD"; printf 'int main(){ %s return 0; }\n' "$body"; } > "$TMP/t.cpp"
  if g++ -std=c++14 -O0 -fsyntax-only "$TMP/t.cpp" 2>"$TMP/ref.err"; then r=OK; else r=FAIL; fi
  if g++ -std=c++98 -DUSE_CXX14 -O0 -I "$INC" -fsyntax-only "$TMP/t.cpp" 2>"$TMP/cc.err"; then c=OK; else c=FAIL; fi
  printf '%-44s ref=%-4s cc=%-4s %s\n' "$name" "$r" "$c" \
    "$( [ "$r" = OK ] && [ "$c" = FAIL ] && echo '<-- C++14 兼容缺口' )" | tee -a "$OUT"
  if [ "$c" = FAIL ]; then
    grep -m1 'error:' "$TMP/cc.err" | sed 's/^/      cc: /' | tee -a "$OUT"
  fi
}

# ---- vector ----
emit vec_insert_value 'NS::vector<int> v(3,1); NS::vector<int>::iterator it=v.insert(v.begin(), 7); (void)it;'
emit vec_insert_n     'NS::vector<int> v(3,1); NS::vector<int>::iterator it=v.insert(v.begin(), (std::size_t)2, 7); (void)it;'
emit vec_insert_range 'NS::vector<int> v(3,1); int a[2]={1,2}; NS::vector<int>::iterator it=v.insert(v.begin(), a, a+2); (void)it;'
emit vec_emplace      'NS::vector<int> v(3,1); NS::vector<int>::iterator it=v.emplace(v.begin(), 7); (void)it;'
emit vec_erase        'NS::vector<int> v(3,1); NS::vector<int>::iterator it=v.erase(v.begin()); (void)it;'
emit vec_data         'NS::vector<int> v(3,1); const int* p=v.data(); (void)p;'
emit vec_emplace_back 'NS::vector<int> v; v.emplace_back(7);'
emit vec_shrink       'NS::vector<int> v(3,1); v.shrink_to_fit();'
# ---- vector<bool> ----
emit vbool_insert_n     'NS::vector<bool> v(3,true); NS::vector<bool>::iterator it=v.insert(v.begin(), (std::size_t)2, true); (void)it;'
emit vbool_insert_range 'NS::vector<bool> v(3,true); bool a[2]={true,false}; NS::vector<bool>::iterator it=v.insert(v.begin(), a, a+2); (void)it;'
emit vbool_emplace      'NS::vector<bool> v(3,true); NS::vector<bool>::iterator it=v.emplace(v.begin(), true); (void)it;'
emit vbool_erase        'NS::vector<bool> v(3,true); NS::vector<bool>::iterator it=v.erase(v.begin()); (void)it;'
# ---- deque ----
emit deq_insert_n     'NS::deque<int> d(3,1); NS::deque<int>::iterator it=d.insert(d.begin(), (std::size_t)2, 7); (void)it;'
emit deq_insert_range 'NS::deque<int> d(3,1); int a[2]={1,2}; NS::deque<int>::iterator it=d.insert(d.begin(), a, a+2); (void)it;'
emit deq_emplace      'NS::deque<int> d(3,1); NS::deque<int>::iterator it=d.emplace(d.begin(), 7); (void)it;'
emit deq_erase        'NS::deque<int> d(3,1); NS::deque<int>::iterator it=d.erase(d.begin()); (void)it;'
emit deq_shrink       'NS::deque<int> d(3,1); d.shrink_to_fit();'
# ---- list ----
emit list_insert_n     'NS::list<int> l(3,1); NS::list<int>::iterator it=l.insert(l.begin(), (std::size_t)2, 7); (void)it;'
emit list_insert_range 'NS::list<int> l(3,1); int a[2]={1,2}; NS::list<int>::iterator it=l.insert(l.begin(), a, a+2); (void)it;'
emit list_emplace      'NS::list<int> l; NS::list<int>::iterator it=l.emplace(l.begin(), 7); (void)it;'
emit list_erase        'NS::list<int> l(3,1); NS::list<int>::iterator it=l.erase(l.begin()); (void)it;'
emit list_splice       'NS::list<int> a(3,1); NS::list<int> b(2,2); a.splice(a.begin(), b);'
# ---- forward_list ----
emit flist_insert_after   'NS::forward_list<int> f(3,1); NS::forward_list<int>::iterator it=f.insert_after(f.before_begin(), 7); (void)it;'
emit flist_insert_after_n 'NS::forward_list<int> f(3,1); NS::forward_list<int>::iterator it=f.insert_after(f.before_begin(), (std::size_t)2, 7); (void)it;'
emit flist_emplace_after  'NS::forward_list<int> f; NS::forward_list<int>::iterator it=f.emplace_after(f.before_begin(), 7); (void)it;'
emit flist_erase_after    'NS::forward_list<int> f(3,1); NS::forward_list<int>::iterator it=f.erase_after(f.before_begin()); (void)it;'
emit flist_splice_after   'NS::forward_list<int> a(3,1); NS::forward_list<int> b(2,2); a.splice_after(a.before_begin(), b);'
# ---- map / set ----
emit map_insert_pair 'NS::map<int,int> m; NS::pair<NS::map<int,int>::iterator,bool> r=m.insert(NS::map<int,int>::value_type(1,2)); (void)r;'
emit map_insert_hint 'NS::map<int,int> m; NS::map<int,int>::iterator it=m.insert(m.begin(), NS::map<int,int>::value_type(1,2)); (void)it;'
emit map_emplace     'NS::map<int,int> m; NS::pair<NS::map<int,int>::iterator,bool> r=m.emplace(1,2); (void)r;'
emit map_erase_it    'NS::map<int,int> m; m[1]=2; NS::map<int,int>::iterator it=m.erase(m.begin()); (void)it;'
emit map_at          'NS::map<int,int> m; m[1]=2; int x=m.at(1); (void)x;'
emit set_insert_pair 'NS::set<int> s; NS::pair<NS::set<int>::iterator,bool> r=s.insert(1); (void)r;'
emit set_erase_it    'NS::set<int> s; s.insert(1); NS::set<int>::iterator it=s.erase(s.begin()); (void)it;'
# ---- unordered ----
emit umap_insert_pair 'NS::unordered_map<int,int> m; NS::pair<NS::unordered_map<int,int>::iterator,bool> r=m.insert(NS::unordered_map<int,int>::value_type(1,2)); (void)r;'
emit umap_insert_hint 'NS::unordered_map<int,int> m; NS::unordered_map<int,int>::iterator it=m.insert(m.begin(), NS::unordered_map<int,int>::value_type(1,2)); (void)it;'
emit umap_emplace     'NS::unordered_map<int,int> m; NS::pair<NS::unordered_map<int,int>::iterator,bool> r=m.emplace(1,2); (void)r;'
emit umap_erase_it    'NS::unordered_map<int,int> m; m[1]=2; NS::unordered_map<int,int>::iterator it=m.erase(m.begin()); (void)it;'
emit umap_bucket      'NS::unordered_map<int,int> m; (void)m.bucket(1); (void)m.bucket_count();'
emit umap_mlf         'NS::unordered_map<int,int> m; m.max_load_factor(0.7f); (void)m.load_factor();'
emit umap_rehash      'NS::unordered_map<int,int> m; m.rehash(100); m.reserve(50);'
emit uset_insert_pair 'NS::unordered_set<int> s; NS::pair<NS::unordered_set<int>::iterator,bool> r=s.insert(1); (void)r;'
emit uset_erase_it    'NS::unordered_set<int> s; s.insert(1); NS::unordered_set<int>::iterator it=s.erase(s.begin()); (void)it;'
echo "结果写入 $OUT"
