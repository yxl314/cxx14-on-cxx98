#!/usr/bin/env bash
# local_sanitizers.sh —— task-53：ASan+UBSan / TSan / FORTIFY 全量构建与 ctest
set -uo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/.." && pwd)"
cd "$REPO"
LOG="$HERE/logs/local-sanitizers.log"
: > "$LOG"
SRC="$HERE/san-src"
rm -rf "$SRC"; mkdir -p "$SRC"
git archive HEAD | tar -xf - -C "$SRC"

build_ctest() { # name extra_cxx_flags extra_link_flags ctest_env
  local name="$1" cxxflags="$2" ldf="$3" envs="$4"
  local B="$HERE/san-build/$name"
  rm -rf "$B"
  echo "=== $name configure $(date +%H:%M:%S) ===" >> "$LOG"
  cmake -S "$SRC" -B "$B" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ \
    -DCMAKE_CXX_FLAGS="$cxxflags" -DCMAKE_EXE_LINKER_FLAGS="$ldf" -DCXX14_ENABLE_INFRA_TESTS=ON \
    > "$HERE/logs/$name-cfg.log" 2>&1
  local crc=$?
  echo "cfg=$crc" >> "$LOG"
  make -C "$B" -j2 > "$HERE/logs/$name-build.log" 2>&1
  local brc=$?
  local warns=$(grep -c 'warning:' "$HERE/logs/$name-build.log" || true)
  echo "build=$brc warns=$warns $(date +%H:%M:%S)" >> "$LOG"
  env $envs ctest --test-dir "$B" -j2 > "$HERE/logs/$name-ctest.log" 2>&1
  local trc=$?
  local summary=$(grep -E 'tests passed|tests failed' "$HERE/logs/$name-ctest.log" | tail -1)
  echo "ctest=$trc $summary" >> "$LOG"
  grep -E 'Failed|Not Run|\*\*\*' "$HERE/logs/$name-ctest.log" | head -20 >> "$LOG"
}

build_ctest asan-ubsan \
  "-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -O1 -g" \
  "-fsanitize=address,undefined" \
  "ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=1 UBSAN_OPTIONS=print_stacktrace=1"

build_ctest tsan \
  "-fsanitize=thread -fno-omit-frame-pointer -O1 -g" \
  "-fsanitize=thread" \
  "TSAN_OPTIONS=halt_on_error=0"

build_ctest fortify \
  "-O3 -D_FORTIFY_SOURCE=2" \
  "" \
  ""

echo "ALL_DONE $(date +%H:%M:%S)" >> "$LOG"
