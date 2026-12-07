#!/usr/bin/env bash
set -u
REPO="${1:?repo}"
INC="$REPO/include"; TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
W='#include <cstdio>
#include <cstddef>
#ifdef USE_CXX14
#include <cxx14/cxx14.hpp>
namespace NS = cxx14;
#else
#include <list>
#include <forward_list>
#include <stack>
#include <queue>
namespace NS = std;
#endif
struct P { bool operator()(int x) const { return x == 2; } };
struct B { bool operator()(int x, int y) const { return x == y; } };
'
emit(){ local n="$1" b="$2"; { printf '%s\n' "$W"; printf 'int main(){ %s return 0; }\n' "$b"; } > "$TMP/t.cpp";
  if g++ -std=c++14 -O0 -fsyntax-only "$TMP/t.cpp" 2>"$TMP/r"; then r=OK; else r=FAIL; fi
  if g++ -std=c++98 -DUSE_CXX14 -O0 -I "$INC" -fsyntax-only "$TMP/t.cpp" 2>"$TMP/c"; then c=OK; else c=FAIL; fi
  printf '%-30s ref=%-4s cc=%-4s\n' "$n" "$r" "$c"; [ "$c" = FAIL ] && grep -m1 error: "$TMP/c" | sed 's/^/   cc: /'; }
emit list_remove_if 'NS::list<int> l(3,2); l.remove_if(P());'
emit list_unique_pred 'NS::list<int> l(3,2); l.unique(B());'
emit flist_remove_if 'NS::forward_list<int> f; f.push_front(2); f.remove_if(P());'
emit flist_unique_pred 'NS::forward_list<int> f; f.push_front(2); f.unique(B());'
emit list_remove 'NS::list<int> l(3,2); l.remove(2);'
emit stack_emplace 'NS::stack<int> s; s.emplace(1); s.swap(s);'
emit queue_emplace 'NS::queue<int> q; q.emplace(1); q.swap(q);'
emit pq_emplace 'NS::priority_queue<int> q; q.emplace(1); q.swap(q);'
emit stack_cmp 'NS::stack<int> a,b; bool x=(a==b); (void)x;'
