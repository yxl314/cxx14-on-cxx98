#!/usr/bin/env bash
# warnings.sh —— variadic 测试 TU 的告警谱（已知线索：gcc5.4 5 条告警根因）
# 用法：bash warnings.sh <repo> [out.txt]
set -u
REPO="${1:?repo}"
OUT="${2:-warnings.txt}"
INC="$REPO/include"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
: > "$OUT"
log() { printf '%s\n' "$*" | tee -a "$OUT"; }
TU="$REPO/tests/unit/variadic/variadic_construct_test.cpp"
GINC="-isystem $REPO/third_party/googletest/include -isystem $REPO/third_party/googletest"
FLAGS="-std=c++98 -Wall -Wextra -pedantic -fsyntax-only"

# 1) 各编译器对 TU 的告警（-I oracle 是 cmake 的真实 include 路径）
for cxx in g++ g++-11 clang++; do
  command -v "$cxx" >/dev/null || continue
  n=$($cxx $FLAGS -I "$REPO/tests/unit/variadic/oracle" -I "$INC" $GINC "$TU" 2>&1 | grep -c 'warning:')
  log "LOCAL  $cxx: warnings=$n"
  $cxx $FLAGS -I "$REPO/tests/unit/variadic/oracle" -I "$INC" $GINC "$TU" 2>&1 | grep 'warning:' | sed 's/^/       /' | tee -a "$OUT" >/dev/null
done
# 2) 远端老编译器（ssh 包装：-F ~/.ssh/config）
SSH="$REPO/../fix-docs-container/_hunt/container/bin/ssh"
[ -x "$SSH" ] || SSH=$(command -v ssh)
for host in ubuntu16 centos6; do
  # 用远端已解包的快照（任一矩阵目录）做同文件编译
  rdir=""
  case "$host" in
    ubuntu16) rdir=~/cxx14-matrix/hunt-tuple-gcc54-O2-64 ;;
    centos6) rdir=~/cxx14-matrix/hunt-tuple-gcc447-O2-64 ;;
  esac
  [ -n "$rdir" ] || continue
  res=$($SSH -o BatchMode=yes -o ConnectTimeout=8 "$host" "cd $rdir 2>/dev/null || exit 1; c++ --version 2>/dev/null | head -1; c++ $FLAGS -I tests/unit/variadic/oracle -I include -isystem third_party/googletest/include -isystem third_party/googletest tests/unit/variadic/variadic_construct_test.cpp 2>&1 | grep 'warning:'" 2>/dev/null)
  first=$(printf '%s\n' "$res" | head -1)
  n=$(printf '%s\n' "$res" | grep -c 'warning:')
  log "REMOTE $host ($first): warnings=$n"
  printf '%s\n' "$res" | grep 'warning:' | sed 's/^/       /' | tee -a "$OUT" >/dev/null
done
# 3) 根因探针：pragma GCC diagnostic ignored "-Wvariadic-macros" 是否生效（按版本）
cat > "$TMP/pragma.cpp" <<'CPP'
#if defined(__GNUC__) && !defined(__clang__)
# pragma GCC diagnostic ignored "-Wvariadic-macros"
#endif
#define M1(a, ...) (a)
int main() { return M1(1); }
CPP
for cxx in g++ g++-11; do
  command -v "$cxx" >/dev/null || continue
  n=$($cxx -std=c++98 -Wall -Wextra -pedantic -fsyntax-only "$TMP/pragma.cpp" 2>&1 | grep -c 'Wvariadic-macros')
  log "PRAGMA $cxx: -Wvariadic-macros 告警=$n（0=pragma 生效）"
done
for host in ubuntu16 centos6; do
  n=$($SSH -o BatchMode=yes -o ConnectTimeout=8 "$host" "printf '#if defined(__GNUC__) && !defined(__clang__)\n# pragma GCC diagnostic ignored \"-Wvariadic-macros\"\n#endif\n#define M1(a, ...) (a)\nint main() { return M1(1); }\n' > /tmp/p.cpp; c++ -std=c++98 -Wall -Wextra -pedantic -fsyntax-only /tmp/p.cpp 2>&1 | grep -c 'variadic'" 2>/dev/null)
  log "PRAGMA $host: -Wvariadic-macros 告警=$n（0=pragma 生效）"
done
log "SUMMARY done"
