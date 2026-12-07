#!/usr/bin/env bash
# ===========================================================================
# run_local.sh —— M-iterator 狩猎本机矩阵（串行，低负载）：
#   gcc15/gcc-11/clang22 × C++11/14/17/20 × O0/O2/O3 × 64/32
#   + C++98 核心（g++/clang++）+ ASan/UBSan。
# ===========================================================================
set -uo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC="$REPO/_hunt/iterator"
LOG="$SRC/logs"
BIN="$SRC/bin"
mkdir -p "$LOG" "$BIN"
pass=0; fail=0; summary=()

record() { # label rc
	if [ "$2" = 0 ]; then echo "PASS $1"; pass=$((pass+1));
	else echo "FAIL $1 rc=$2"; fail=$((fail+1)); summary+=("$1"); fi
}

run_cfg() { # cxx std opt arch flags label
	local cxx=$1 std=$2 opt=$3 arch=$4 extra=$5 label=$6
	local flags="-std=$std -$opt -Wall -Wextra -pedantic -Werror -I include $extra"
	[ "$arch" = 32 ] && flags="$flags -m32"
	if $cxx $flags _hunt/iterator/hunt_iterator.cpp -o "$BIN/$label" \
			>"$LOG/$label-build.log" 2>&1; then
		if "$BIN/$label" >"$LOG/$label.txt" 2>&1; then
			record "$label" 0
			tail -1 "$LOG/$label.txt" | sed 's/^/    /'
		else
			record "$label" 1
			grep FAIL "$LOG/$label.txt" | head -3 | sed 's/^/    /'
		fi
	else
		record "$label" 1
		tail -3 "$LOG/$label-build.log" | sed 's/^/    /'
	fi
}

echo "=== 本机矩阵：gcc15/gcc11/clang22 × C++11/14/17/20 × O0/O2/O3 × 64/32 ==="
for cfg in "g++ c++11 O2 64" "g++ c++11 O0 64" "g++ c++11 O3 64" \
           "g++ c++14 O2 64" "g++ c++17 O2 64" "g++ c++20 O2 64" \
           "g++-11 c++11 O2 64" "g++-11 c++11 O3 64" \
           "clang++ c++11 O2 64" "clang++ c++11 O0 64" "clang++ c++11 O3 64" \
           "clang++ c++14 O2 64" "clang++ c++17 O2 64" "clang++ c++20 O2 64"; do
	set -- $cfg
	run_cfg "$1" "$2" "$3" "$4" "" "local-$1-$2-$3-$4"
done
# 32 位（本机 g++ 有 multilib；g++-11 无）
run_cfg g++ c++11 O2 32 "" local-gcc15-cxx11-O2-32
run_cfg g++ c++11 O3 32 "" local-gcc15-cxx11-O3-32
run_cfg clang++ c++11 O2 32 "" local-clang22-cxx11-O2-32

echo ""
echo "=== C++98 核心模式（无 C++11 API 的 std 对照） ==="
run_cfg g++ c++98 O2 64 "" cxx98-g++
run_cfg clang++ c++98 O2 64 "" cxx98-clang++

echo ""
echo "=== ASan/UBSan（O1+g，cxx14+std 差分） ==="
for cxx in g++ clang++; do
	label="san-$cxx"
	if $cxx -std=c++11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
			-Wall -Wextra -pedantic -Werror -I include \
			_hunt/iterator/hunt_iterator.cpp -o "$BIN/$label" \
			>"$LOG/$label-build.log" 2>&1; then
		if ASAN_OPTIONS=verify_asan_link_order=0 UBSAN_OPTIONS=halt_on_error=1 \
			"$BIN/$label" >"$LOG/$label.txt" 2>&1; then
			record "$label" 0
			tail -1 "$LOG/$label.txt" | sed 's/^/    /'
		else
			record "$label" 1
		fi
	else
		record "$label" 1
		tail -3 "$LOG/$label-build.log" | sed 's/^/    /'
	fi
done

echo ""
echo "=== 汇总：PASS $pass / FAIL $fail ==="
[ "${#summary[@]}" -eq 0 ] || printf 'FAILED: %s\n' "${summary[*]}"
