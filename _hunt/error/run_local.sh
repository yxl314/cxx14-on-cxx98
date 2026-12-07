#!/usr/bin/env bash
# ===========================================================================
# run_local.sh —— M-error 狩猎：本机矩阵（gcc15 / gcc11 / clang22 ×
# 优化 × 64/32 位 + ASan/UBSan/TSan + C++98 核心模式 + -fno-exceptions）。
# 产物：_hunt/error/logs/local-*.log；汇总打印。
# ===========================================================================
set -uo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC="$REPO/_hunt/error"
LOG="$SRC/logs"
BIN="$SRC/bin"
INC="$REPO/include"
mkdir -p "$LOG" "$BIN"
cd "$REPO" || exit 2

pass=0
fail=0
fail_list=()

run_one() { # label compiler std opt arch extra...
	local label=$1 cxx=$2 std=$3 opt=$4 arch=$5
	shift 5
	local flags=(-std="$std" "-$opt" -Wall -Wextra -pedantic -Werror -I "$INC")
	[ "$arch" = 32 ] && flags+=(-m32)
	local exe="$BIN/$label-ep"
	if ! "$cxx" "${flags[@]}" "$@" "$SRC/hunt_exception_ptr.cpp" \
			-o "$exe" -pthread > "$LOG/$label-ep-build.log" 2>&1; then
		echo "FAIL $label (exception_ptr build)"; fail=$((fail+1)); fail_list+=("$label-build")
		return
	fi
	if ! "$exe" > "$LOG/$label-ep.txt" 2>&1; then
		echo "FAIL $label (exception_ptr run)"; fail=$((fail+1)); fail_list+=("$label-ep")
		return
	fi
	local exe2="$BIN/$label-ec"
	if ! "$cxx" "${flags[@]}" "$@" "$SRC/hunt_error_code.cpp" \
			"$SRC/hunt_error_code_tu.cpp" -o "$exe2" \
			> "$LOG/$label-ec-build.log" 2>&1; then
		echo "FAIL $label (error_code build)"; fail=$((fail+1)); fail_list+=("$label-ec-build")
		return
	fi
	if ! "$exe2" > "$LOG/$label-ec.txt" 2>&1; then
		echo "FAIL $label (error_code run)"; fail=$((fail+1)); fail_list+=("$label-ec")
		return
	fi
	local epline errline
	epline=$(tail -1 "$LOG/$label-ep.txt")
	errline=$(tail -1 "$LOG/$label-ec.txt")
	echo "PASS $label | $epline | $errline"
	pass=$((pass+1))
}

echo "=== 本机矩阵：gcc15/gcc11/clang22 × O0/O2/O3 × 64/32 ==="
run_one gcc15-cxx11-O3-64   g++     c++11 O3 64
run_one gcc15-cxx11-O2-64   g++     c++11 O2 64
run_one gcc15-cxx11-O0-64   g++     c++11 O0 64
run_one gcc15-cxx14-O2-64   g++     c++14 O2 64
run_one gcc15-cxx17-O2-64   g++     c++17 O2 64
run_one gcc15-cxx20-O2-64   g++     c++20 O2 64
run_one gcc15-cxx11-O3-32   g++     c++11 O3 32
run_one gcc15-cxx11-O2-32   g++     c++11 O2 32
run_one gcc11-cxx11-O2-64   g++-11  c++11 O2 64
run_one gcc11-cxx11-O2-32   g++-11  c++11 O2 32
run_one clang22-cxx11-O3-64 clang++ c++11 O3 64
run_one clang22-cxx11-O2-64 clang++ c++11 O2 64
run_one clang22-cxx11-O2-32 clang++ c++11 O2 32
run_one clang22-cxx20-O2-64 clang++ c++20 O2 64

echo ""
echo "=== C++98 核心模式（无 std oracle；cxx14 自身语义） ==="
for cxx in g++ clang++; do
	label="cxx98-$cxx"
	if "$cxx" -std=c++98 -O2 -Wall -Wextra -pedantic -Werror -I "$INC" \
			"$SRC/hunt_exception_ptr.cpp" -o "$BIN/$label-ep" \
			> "$LOG/$label-build.log" 2>&1 \
	   && "$BIN/$label-ep" > "$LOG/$label.txt" 2>&1; then
		echo "PASS $label | $(tail -1 "$LOG/$label.txt")"; pass=$((pass+1))
	else
		echo "FAIL $label"; fail=$((fail+1)); fail_list+=("$label")
	fi
done

echo ""
echo "=== -fno-exceptions 编译（error.hpp 降级契约） ==="
for cxx in g++ clang++; do
	for std in c++98 c++11; do
		label="noexc-$cxx-$std"
		if printf '#include <cxx14/error/error.hpp>\nint main() { return 0; }\n' \
			| "$cxx" -std=$std -fno-exceptions -Wall -Wextra -pedantic -Werror \
			          -I "$INC" -x c++ - -o "$BIN/$label" \
			          > "$LOG/$label.log" 2>&1; then
			echo "PASS $label"; pass=$((pass+1))
		else
			echo "FAIL $label"; fail=$((fail+1)); fail_list+=("$label")
			head -5 "$LOG/$label.log"
		fi
	done
done

echo ""
echo "=== ASan/UBSan（cxx14 语义 + std 差分） ==="
for cxx in g++ clang++; do
	label="san-$cxx"
	flags=(-std=c++11 -O1 -g -fsanitize=address,undefined
	       -fno-omit-frame-pointer -Wall -Wextra -pedantic -Werror -I "$INC")
	if "$cxx" "${flags[@]}" "$SRC/hunt_exception_ptr.cpp" \
			-o "$BIN/$label-ep" -pthread > "$LOG/$label-ep-build.log" 2>&1 \
	   && ASAN_OPTIONS=detect_leaks=1:abort_on_error=1:verify_asan_link_order=0 \
	      UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
	      "$BIN/$label-ep" > "$LOG/$label-ep.txt" 2>&1; then
		echo "PASS $label exception_ptr | $(tail -1 "$LOG/$label-ep.txt")"
		pass=$((pass+1))
	else
		echo "FAIL $label exception_ptr"; fail=$((fail+1)); fail_list+=("$label-ep")
		tail -20 "$LOG/$label-ep-build.log" "$LOG/$label-ep.txt" 2>/dev/null | head -30
	fi
	if "$cxx" "${flags[@]}" "$SRC/hunt_error_code.cpp" \
			"$SRC/hunt_error_code_tu.cpp" -o "$BIN/$label-ec" \
			> "$LOG/$label-ec-build.log" 2>&1 \
	   && ASAN_OPTIONS=detect_leaks=1:abort_on_error=1:verify_asan_link_order=0 \
	      UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
	      "$BIN/$label-ec" > "$LOG/$label-ec.txt" 2>&1; then
		echo "PASS $label error_code | $(tail -1 "$LOG/$label-ec.txt")"
		pass=$((pass+1))
	else
		echo "FAIL $label error_code"; fail=$((fail+1)); fail_list+=("$label-ec")
		tail -20 "$LOG/$label-ec-build.log" "$LOG/$label-ec.txt" 2>/dev/null | head -30
	fi
done

echo ""
echo "=== TSan（exception_ptr 跨线程迁移/并发拷贝） ==="
if g++ -std=c++11 -O1 -g -fsanitize=thread -fno-omit-frame-pointer \
		-Wall -Wextra -pedantic -Werror -I "$INC" \
		"$SRC/hunt_exception_ptr.cpp" -o "$BIN/tsan-ep" -pthread \
		> "$LOG/tsan-build.log" 2>&1 \
   && TSAN_OPTIONS=halt_on_error=1 "$BIN/tsan-ep" > "$LOG/tsan.txt" 2>&1; then
	echo "PASS tsan | $(tail -1 "$LOG/tsan.txt")"; pass=$((pass+1))
else
	echo "FAIL tsan"; fail=$((fail+1)); fail_list+=("tsan")
	tail -30 "$LOG/tsan-build.log" "$LOG/tsan.txt" 2>/dev/null | head -40
fi

echo ""
echo "=== 未定义行为/空重抛终止语义（子进程退出码） ==="
"$BIN/gcc15-cxx11-O2-64-ep" --rethrow-null >/dev/null 2>&1
rc=$?; echo "rethrow_exception(null)   rc=$rc（前置条件违反=UB；glibc/libstdc++ 同段错误）"
"$BIN/gcc15-cxx11-O2-64-ep" --rethrow-nested-null >/dev/null 2>&1
rc=$?; if [ "$rc" = 134 ]; then echo "PASS nested rethrow(null) => terminate (SIGABRT)"; pass=$((pass+1)); else echo "FAIL nested rethrow(null) rc=$rc"; fail=$((fail+1)); fi
"$BIN/gcc15-cxx11-O2-64-ep" --std-rethrow-null >/dev/null 2>&1
rc=$?; echo "std::rethrow_exception(null) rc=$rc（对照：与 cxx14 同为段错误）"

echo ""
echo "=== 汇总：PASS $pass / FAIL $fail ==="
[ "$fail" -eq 0 ] || { printf 'FAILED: %s\n' "${fail_list[*]}"; exit 1; }
