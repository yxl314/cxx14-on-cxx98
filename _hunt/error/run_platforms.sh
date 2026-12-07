#!/usr/bin/env bash
# ===========================================================================
# run_platforms.sh —— M-error 狩猎：6 平台矩阵（本机 + ubuntu22/ubuntu16/
# centos6/macos/win11；gcc/clang/MSVC × O2/O3 × 64/32 + errno/消息矩阵）。
#
# 通过 ssh 把 include/ 与狩猎源打包到远端 ~/cxx14-hunt，远端编译运行后把
# 输出回传本地 logs/platform-*.log。不修改远端仓库/主检出。
# ===========================================================================
set -uo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC="$REPO/_hunt/error"
LOG="$SRC/logs"
mkdir -p "$LOG"
SSH_OPTS=(-F "$HOME/.ssh/config" -o UserKnownHostsFile=/dev/null
          -o GlobalKnownHostsFile=/dev/null -o BatchMode=yes
          -o ConnectTimeout=20 -o LogLevel=ERROR)
SSH=(ssh "${SSH_OPTS[@]}")
pass=0
fail=0
skip=0
summary=()

pack() { # pack <host>
	local host=$1
	tar -C "$REPO" -cf - include \
		_hunt/error/hunt_exception_ptr.cpp \
		_hunt/error/hunt_error_code.cpp \
		_hunt/error/hunt_error_code_tu.cpp \
		_hunt/error/hunt_errno_matrix.cpp \
		| "${SSH[@]}" "$host" \
			'mkdir -p "$HOME/cxx14-hunt" && tar -C "$HOME/cxx14-hunt" -xf -' \
		2>/dev/null
}

record() { # record <platform> <compiler> <config> <rc>
	local plat=$1 comp=$2 cfg=$3 rc=$4
	if [ "$rc" = 0 ]; then
		echo "PASS [$plat/$comp/$cfg]"; pass=$((pass+1))
	else
		echo "FAIL [$plat/$comp/$cfg] rc=$rc"; fail=$((fail+1))
		summary+=("$plat/$comp/$cfg rc=$rc")
	fi
}

# 远端通用编译+运行（POSIX shell；参数：host label cxx std opt arch）
remote_posix() {
	local host=$1 label=$2 cxx=$3 std=$4 opt=$5 arch=$6
	local flags="-std=$std -$opt -Wall -Wextra -pedantic -Werror -I include"
	[ "$arch" = 32 ] && flags="$flags -m32"
	local log="$LOG/platform-$label.log"
	"${SSH[@]}" "$host" "cd \$HOME/cxx14-hunt && rm -f ep ec en && \
		$cxx $flags _hunt/error/hunt_exception_ptr.cpp -o ep -pthread && ./ep && \
		$cxx $flags _hunt/error/hunt_error_code.cpp _hunt/error/hunt_error_code_tu.cpp -o ec && ./ec && \
		$cxx -std=$std -$opt -I include _hunt/error/hunt_errno_matrix.cpp -o en && ./en" \
		>"$log" 2>&1
	local rc=$?
	record "$label" "$cxx" "$std/$opt/$arch" "$rc"
	if [ "$rc" = 0 ]; then
		grep -E '^\[hunt_(exception_ptr|error_code)\]|^ENV ' "$log" | tail -3
	else
		tail -6 "$log"
	fi
}

# 远端 errno 矩阵单独落盘（编译失败记录 N/A）
remote_errno() {
	local host=$1 label=$2 cxx=$3 std=$4 opt=$5
	local flags="-std=$std -$opt -Wall -Wextra -pedantic -Werror -I include"
	local log="$LOG/errno-$label.log"
	"${SSH[@]}" "$host" "cd \$HOME/cxx14-hunt && rm -f en && \
		$cxx $flags _hunt/error/hunt_errno_matrix.cpp -o en && ./en" \
		>"$log" 2>&1
	local rc=$?
	if [ "$rc" = 0 ]; then
		record "errno-$label" "$cxx" "$std/$opt" 0
	else
		echo "SKIP errno-$label（编译/运行失败）"; skip=$((skip+1))
		tail -3 "$log"
	fi
}

echo "=== 平台矩阵：ubuntu22 / ubuntu16 / centos6 / macos / win11 ==="

# ---------------- ubuntu22：gcc 11.4 + clang 14 ----------------
pack ubuntu22
remote_posix ubuntu22 ubuntu22-gcc11-O2-64  g++     c++11 O2 64
remote_posix ubuntu22 ubuntu22-gcc11-O3-64  g++     c++11 O3 64
remote_posix ubuntu22 ubuntu22-gcc11-O2-32  g++     c++11 O2 32
remote_posix ubuntu22 ubuntu22-clang14-O2-64 clang++ c++11 O2 64
remote_posix ubuntu22 ubuntu22-clang14-O2-32 clang++ c++11 O2 32
remote_errno ubuntu22 ubuntu22-gcc11 g++ c++11 O2

# ---------------- ubuntu16：gcc 5.4 + clang 3.8 ----------------
pack ubuntu16
remote_posix ubuntu16 ubuntu16-gcc54-O2-64   g++     c++11 O2 64
remote_posix ubuntu16 ubuntu16-gcc54-O3-64   g++     c++11 O3 64
remote_posix ubuntu16 ubuntu16-gcc54-O2-32   g++     c++11 O2 32
remote_posix ubuntu16 ubuntu16-clang38-O2-64 clang++ c++11 O2 64
remote_errno ubuntu16 ubuntu16-gcc54 g++ c++11 O2

# ---------------- centos6：gcc 4.4.7 + clang 3.4 ----------------
pack centos6
remote_posix centos6 centos6-gcc447-cxx0x-O2-64 g++     c++0x O2 64
remote_posix centos6 centos6-gcc447-cxx0x-O3-64 g++     c++0x O3 64
remote_posix centos6 centos6-gcc447-cxx0x-O2-32 g++     c++0x O2 32
remote_posix centos6 centos6-clang34-cxx0x-O2-64 clang++ c++0x O2 64
remote_errno centos6 centos6-gcc447 g++ c++0x O2

# ---------------- macos：AppleClang 17 ----------------
pack macos
remote_posix macos macos-appleclang-O2-64 clang++ c++11 O2 64
remote_posix macos macos-appleclang-O3-64 clang++ c++11 O3 64
remote_posix macos macos-appleclang-O2-32 clang++ c++11 O2 32
remote_errno macos macos-appleclang clang++ c++11 O2

# ---------------- win11：MSVC 14.51（vcvars + cmd.exe） ----------------
echo "--- win11 (MSVC, vcvars) ---"
VCVARS='D:\\Program Files\\Microsoft Visual Studio\\VC\\Auxiliary\\Build'
if tar -C "$REPO" -cf - include \
		_hunt/error/hunt_exception_ptr.cpp \
		_hunt/error/hunt_error_code.cpp \
		_hunt/error/hunt_error_code_tu.cpp \
		_hunt/error/hunt_errno_matrix.cpp \
		| "${SSH[@]}" win11 'chcp 65001 >nul & mkdir "%USERPROFILE%\cxx14-hunt" 2>nul & tar -C "%USERPROFILE%\cxx14-hunt" -xf -' \
		2>"$LOG/platform-win11-pack.log"; then
	echo "PASS win11 pack"; pass=$((pass+1))
else
	echo "FAIL win11 pack"; fail=$((fail+1)); summary+=("win11-pack")
fi

win11_cl() { # label vcvars arch std opt srcs exe
	local label=$1 vcvars=$2 arch=$3 std=$4 opt=$5 srcs=$6 exe=$7
	local log="$LOG/platform-$label.log"
	"${SSH[@]}" win11 "chcp 65001 >nul & cd /d %USERPROFILE%\\cxx14-hunt && \
		call \"$VCVARS\\$vcvars\" >nul 2>&1 && \
		cl /nologo /utf-8 /std:$std /EHsc /$opt /W4 /I include $srcs /Fe:$exe" \
		>"$log" 2>&1
	local rc=$?
	record "$label" cl "/utf-8 /std:$std /$opt /$arch" "$rc"
	if [ "$rc" = 0 ]; then tail -2 "$log"; else tail -10 "$log"; fi
}

win11_runexe() { # label exe
	local label=$1 exe=$2
	if "${SSH[@]}" win11 "cd /d %USERPROFILE%\\cxx14-hunt && if exist $exe ($exe) else (exit 9)" \
			>"$LOG/platform-$label-run.log" 2>&1; then
		record "$label-run" cl "run" 0
		tail -2 "$LOG/platform-$label-run.log"
	else
		echo "FAIL [$label-run]"; fail=$((fail+1)); summary+=("$label-run")
	fi
}

# x64 + C++14（README 口径），再测 C++17（标准下限探测）与 Win32（32 位）。
win11_cl win11-msvc-x64-cxx14-x64 vcvars64.bat x64 c++14 O2 \
	_hunt\\error\\hunt_exception_ptr.cpp ep.exe
win11_runexe win11-msvc-x64-cxx14 ep.exe
win11_cl win11-msvc-x64-cxx17-x64 vcvars64.bat x64 c++17 O2 \
	_hunt\\error\\hunt_exception_ptr.cpp ep17.exe
win11_runexe win11-msvc-x64-cxx17 ep17.exe
win11_cl win11-msvc-x64-cxx14-ec-x64 vcvars64.bat x64 c++14 O2 \
	"_hunt\\error\\hunt_error_code.cpp _hunt\\error\\hunt_error_code_tu.cpp" ec.exe
win11_runexe win11-msvc-x64-cxx14-ec ec.exe
win11_cl win11-msvc-x64-cxx14-en-x64 vcvars64.bat x64 c++14 O2 \
	_hunt\\error\\hunt_errno_matrix.cpp en.exe
win11_runexe win11-msvc-x64-cxx14-en en.exe
# Win32（32 位 MSVC）x86 目标
win11_cl win11-msvc-Win32-cxx14 vcvars32.bat Win32 c++14 O2 \
	_hunt\\error\\hunt_exception_ptr.cpp ep32.exe
win11_runexe win11-msvc-Win32-cxx14 ep32.exe
win11_cl win11-msvc-Win32-cxx14-en vcvars32.bat Win32 c++14 O2 \
	_hunt\\error\\hunt_errno_matrix.cpp en32.exe
win11_runexe win11-msvc-Win32-cxx14-en en32.exe

echo ""
echo ""
echo "=== 汇总：PASS $pass / FAIL $fail / SKIP $skip ==="
[ "$fail" -eq 0 ] || { printf 'FAILED: %s\n' "${summary[*]}"; exit 1; }
