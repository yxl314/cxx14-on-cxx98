#!/bin/bash
# 本地并发模块验证驱动：TSan / ASan+UBSan / -m32 / O3。
# 产物全部落在 _hunt/concurrency/ 下。
set -u
cd "$(dirname "$0")"
REPO=../..
LOGS=.

targets() { # $1 build dir
  cmake --build "$1" --target help 2>/dev/null \
    | grep -E '^\.\.\. cxx14_test_(unit_concurrency|integration_phase2_concurrency|unit_cxx14_selfsuff_concurrency|unit_atomic_atomic_concurrency)' \
    | sed 's/^\.\.\. //' | tr '\n' ' '
}

echo "=== [1/4] TSan full build ==="
cmake --build build-tsan -j2 > "$LOGS/tsan-build.log" 2>&1
echo "tsan build rc=$?  warnings=$(grep -c 'warning:' "$LOGS/tsan-build.log" 2>/dev/null || echo 0)"
ctest --test-dir build-tsan -R 'concurrency' --output-on-failure -j2 > "$LOGS/tsan-ctest.log" 2>&1
echo "tsan ctest rc=$?  $(grep -E 'tests passed|tests failed' "$LOGS/tsan-ctest.log" | tail -1)"

echo "=== [2/4] ASan+UBSan ==="
cmake -S "$REPO" -B build-asan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g -O1" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined" > "$LOGS/asan-cfg.log" 2>&1
echo "asan cfg rc=$?"
cmake --build build-asan -j2 --target $(targets build-asan) > "$LOGS/asan-build.log" 2>&1
echo "asan build rc=$?  warnings=$(grep -c 'warning:' "$LOGS/asan-build.log" 2>/dev/null || echo 0)"
UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 ASAN_OPTIONS=detect_leaks=1 \
  ctest --test-dir build-asan -R 'concurrency' --output-on-failure -j2 > "$LOGS/asan-ctest.log" 2>&1
echo "asan ctest rc=$?  $(grep -E 'tests passed|tests failed' "$LOGS/asan-ctest.log" | tail -1)"

echo "=== [3/4] 32-bit -m32 ==="
cmake -S "$REPO" -B build-32 -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-m32 -O2 -g" \
  -DCMAKE_C_FLAGS="-m32" -DCMAKE_EXE_LINKER_FLAGS="-m32" > "$LOGS/32-cfg.log" 2>&1
echo "32 cfg rc=$?"
cmake --build build-32 -j2 --target $(targets build-32) > "$LOGS/32-build.log" 2>&1
echo "32 build rc=$?  warnings=$(grep -c 'warning:' "$LOGS/32-build.log" 2>/dev/null || echo 0)"
ctest --test-dir build-32 -R 'concurrency' --output-on-failure -j2 > "$LOGS/32-ctest.log" 2>&1
echo "32 ctest rc=$?  $(grep -E 'tests passed|tests failed' "$LOGS/32-ctest.log" | tail -1)"

echo "=== [4/4] O3 + -Werror ==="
cmake -S "$REPO" -B build-o3 -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-O3 -Werror" > "$LOGS/o3-cfg.log" 2>&1
echo "o3 cfg rc=$?"
cmake --build build-o3 -j2 --target $(targets build-o3) > "$LOGS/o3-build.log" 2>&1
echo "o3 build rc=$?  warnings=$(grep -c 'warning:' "$LOGS/o3-build.log" 2>/dev/null || echo 0)"
ctest --test-dir build-o3 -R 'concurrency' --output-on-failure -j2 > "$LOGS/o3-ctest.log" 2>&1
echo "o3 ctest rc=$?  $(grep -E 'tests passed|tests failed' "$LOGS/o3-ctest.log" | tail -1)"

echo "=== DONE ==="
