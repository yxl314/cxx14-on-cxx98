#!/usr/bin/env bash
# ===========================================================================
# run_hosts_lean.sh —— M-error 6 平台矩阵（轻量传输 + 重试版）。
#
# 只传 4 个 harness 源文件（include/ 已由前次全量包留在远端 ~/cxx14-hunt/；
# 若缺失则回退补传 include）。远端编译运行，结果回传 logs/。
# ssh 在团队并发下偶发 banner 超时：每主机重试 3 次、连接超时 45s。
# ===========================================================================
set -uo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC="$REPO/_hunt/error"
LOG="$SRC/logs"
mkdir -p "$LOG"
SSH_OPTS=(-F "$HOME/.ssh/config" -o UserKnownHostsFile=/dev/null
          -o GlobalKnownHostsFile=/dev/null -o BatchMode=yes
          -o ConnectTimeout=45 -o ServerAliveInterval=15
          -o ServerAliveCountMax=4 -o LogLevel=ERROR)
SSH=(ssh "${SSH_OPTS[@]}")
pass=0; fail=0; skip=0; infrafail=0
summary=()
infra=()

hunt_sshr() { # 带重试执行远端命令：host cmd...；成功返回 0
	local host=$1; shift
	local i rc
	for i in 1 2 3; do
		timeout 600 "${SSH[@]}" "$host" "$@" && return 0
		rc=$?
		sleep $((i * 5))
	done
	return "$rc"
}

record() { # record platform compiler config rc
	if [ "$4" = 0 ]; then
		echo "PASS [$1/$2/$3]"; pass=$((pass+1))
	else
		echo "FAIL [$1/$2/$3] rc=$4"; fail=$((fail+1))
		summary+=("$1/$2/$3 rc=$4")
	fi
}

infra_fail() {
	echo "INFRA-SKIP [$1] $2"; infrafail=$((infrafail+1))
	infra+=("$1: $2")
}

# 传 harness（小包）；include 缺失时补传
push_src() { # host
	local host=$1
	local tar_cmd='mkdir -p "$HOME/cxx14-hunt/_hunt/error" && tar -C "$HOME/cxx14-hunt" -xf -'
	for i in 1 2; do
		if tar -C "$REPO" -cf - \
			_hunt/error/hunt_exception_ptr.cpp \
			_hunt/error/hunt_error_code.cpp \
			_hunt/error/hunt_error_code_tu.cpp \
			_hunt/error/hunt_errno_matrix.cpp \
			| timeout 90 "${SSH[@]}" "$host" "$tar_cmd" 2>/dev/null; then
			return 0
		fi
		sleep $((i * 5))
	done
	return 1
}

ensure_include() { # host：远端 include 缺失则补传（4.2MB）
	local host=$1
	if hunt_sshr "$host" 'test -f "$HOME/cxx14-hunt/include/cxx14/error/error.hpp"' \
			>/dev/null 2>&1; then
		return 0
	fi
	echo "  [transfer] $host include/ 缺失，补传"
	for i in 1 2 3; do
		if tar -C "$REPO" -cf - include \
			| timeout 240 "${SSH[@]}" "$host" \
				'mkdir -p "$HOME/cxx14-hunt" && tar -C "$HOME/cxx14-hunt" -xf -' \
				2>/dev/null; then
			return 0
		fi
		sleep $((i * 5))
	done
	return 1
}

posix_cfg() { # host label cxx std opt arch
	local host=$1 label=$2 cxx=$3 std=$4 opt=$5 arch=$6
	local flags="-std=$std -$opt -Wall -Wextra -pedantic -Werror -I include"
	[ "$arch" = 32 ] && flags="$flags -m32"
	local log="$LOG/platform-$label.log"
	local cmd="cd \$HOME/cxx14-hunt && rm -f ep ec en && \
		$cxx $flags _hunt/error/hunt_exception_ptr.cpp -o ep -pthread && ./ep && \
		$cxx $flags _hunt/error/hunt_error_code.cpp _hunt/error/hunt_error_code_tu.cpp -o ec && ./ec && \
		$cxx -std=$std -$opt -I include _hunt/error/hunt_errno_matrix.cpp -o en && ./en"
	if ! hunt_sshr "$host" "$cmd" >"$log" 2>&1; then
		if grep -qE '^(FAIL|.*error:|.*错误)' "$log"; then
			record "$label" "$cxx" "$std/$opt/$arch" 1
		else
			infra_fail "$label" "ssh/远端执行超时或失败"
		fi
		return
	fi
	record "$label" "$cxx" "$std/$opt/$arch" 0
	grep -E '^\[hunt_(exception_ptr|error_code)\]' "$log" | tail -2 | sed 's/^/    /'
	grep -E '^\[hunt_error_code\]' "$log" >/dev/null || true
}

echo "=== M-error 平台矩阵（轻量传输+重试） ==="
reachable() { # host：2 次短超时探活
	local host=$1
	for i in 1 2; do
		if timeout 30 "${SSH[@]}" "$host" 'echo OK' >/dev/null 2>&1; then
			return 0
		fi
		sleep 2
	done
	return 1
}
POSIX_HOSTS=()
for host in ubuntu22 ubuntu16 centos6 macos; do
	if ! reachable "$host"; then
		infra_fail "$host" "ssh 不可达/探活超时（团队并发矩阵占用）"
		continue
	fi
	if ! push_src "$host"; then
		infra_fail "$host" "harness 传输失败"
		continue
	fi
	if ! ensure_include "$host"; then
		infra_fail "$host" "include 传输失败"
		continue
	fi
	POSIX_HOSTS+=("$host")
done

# Linux / macOS 配置
if [[ " ${POSIX_HOSTS[*]} " == *" ubuntu22 "* ]]; then
	posix_cfg ubuntu22 ubuntu22-gcc11-O2-64  g++     c++11 O2 64
fi
if [[ " ${POSIX_HOSTS[*]} " == *" ubuntu22 "* ]]; then
	posix_cfg ubuntu22 ubuntu22-gcc11-O3-64  g++     c++11 O3 64
fi
if [[ " ${POSIX_HOSTS[*]} " == *" ubuntu22 "* ]]; then
	posix_cfg ubuntu22 ubuntu22-gcc11-O2-32  g++     c++11 O2 32
fi
if [[ " ${POSIX_HOSTS[*]} " == *" ubuntu22 "* ]]; then
	posix_cfg ubuntu22 ubuntu22-clang14-O2-64 clang++ c++11 O2 64
fi
if [[ " ${POSIX_HOSTS[*]} " == *" ubuntu22 "* ]]; then
	posix_cfg ubuntu22 ubuntu22-clang14-O2-32 clang++ c++11 O2 32
fi
if [[ " ${POSIX_HOSTS[*]} " == *" ubuntu16 "* ]]; then
	posix_cfg ubuntu16 ubuntu16-gcc54-O2-64   g++     c++11 O2 64
fi
if [[ " ${POSIX_HOSTS[*]} " == *" ubuntu16 "* ]]; then
	posix_cfg ubuntu16 ubuntu16-gcc54-O3-64   g++     c++11 O3 64
fi
if [[ " ${POSIX_HOSTS[*]} " == *" ubuntu16 "* ]]; then
	posix_cfg ubuntu16 ubuntu16-gcc54-O2-32   g++     c++11 O2 32
fi
if [[ " ${POSIX_HOSTS[*]} " == *" ubuntu16 "* ]]; then
	posix_cfg ubuntu16 ubuntu16-clang38-O2-64 clang++ c++11 O2 64
fi
if [[ " ${POSIX_HOSTS[*]} " == *" centos6 "* ]]; then
	posix_cfg centos6 centos6-gcc447-cxx0x-O2-64 g++     c++0x O2 64
fi
if [[ " ${POSIX_HOSTS[*]} " == *" centos6 "* ]]; then
	posix_cfg centos6 centos6-gcc447-cxx0x-O3-64 g++     c++0x O3 64
fi
if [[ " ${POSIX_HOSTS[*]} " == *" centos6 "* ]]; then
	posix_cfg centos6 centos6-gcc447-cxx0x-O2-32 g++     c++0x O2 32
fi
if [[ " ${POSIX_HOSTS[*]} " == *" centos6 "* ]]; then
	posix_cfg centos6 centos6-clang34-cxx0x-O2-64 clang++ c++0x O2 64
fi
if [[ " ${POSIX_HOSTS[*]} " == *" macos "* ]]; then
	posix_cfg macos macos-appleclang-O2-64 clang++ c++11 O2 64
fi
if [[ " ${POSIX_HOSTS[*]} " == *" macos "* ]]; then
	posix_cfg macos macos-appleclang-O3-64 clang++ c++11 O3 64
fi
if [[ " ${POSIX_HOSTS[*]} " == *" macos "* ]]; then
	posix_cfg macos macos-appleclang-O2-32 clang++ c++11 O2 32
fi

# errno/message 矩阵单独落盘（6 平台）
errno_cfg() { # host label cxx std opt
	local host=$1 label=$2 cxx=$3 std=$4 opt=$5
	local log="$LOG/errno-$label.log"
	local flags="-std=$std -$opt -Wall -Wextra -pedantic -Werror -I include"
	if hunt_sshr "$host" "cd \$HOME/cxx14-hunt && \
		$cxx $flags _hunt/error/hunt_errno_matrix.cpp -o en && ./en" \
			>"$log" 2>&1; then
		record "errno-$label" "$cxx" "$std/$opt" 0
	else
		infra_fail "errno-$label" "远端编译/运行失败"
	fi
}
if [[ " ${POSIX_HOSTS[*]} " == *" ubuntu22 "* ]]; then
	errno_cfg ubuntu22 ubuntu22-gcc11 g++ c++11 O2
fi
if [[ " ${POSIX_HOSTS[*]} " == *" ubuntu16 "* ]]; then
	errno_cfg ubuntu16 ubuntu16-gcc54 g++ c++11 O2
fi
if [[ " ${POSIX_HOSTS[*]} " == *" centos6 "* ]]; then
	errno_cfg centos6 centos6-gcc447 g++ c++0x O2
fi
if [[ " ${POSIX_HOSTS[*]} " == *" macos "* ]]; then
	errno_cfg macos macos-appleclang clang++ c++11 O2
fi

# ---------------- win11：MSVC vcvars64/32 ----------------
VCVARS='D:\\Program Files\\Microsoft Visual Studio\\VC\\Auxiliary\\Build'
echo "--- win11 (MSVC, vcvars) ---"
push_win() {
	for i in 1 2; do
		if tar -C "$REPO" -cf - \
			_hunt/error/hunt_exception_ptr.cpp \
			_hunt/error/hunt_error_code.cpp \
			_hunt/error/hunt_error_code_tu.cpp \
			_hunt/error/hunt_errno_matrix.cpp \
			| timeout 180 "${SSH[@]}" win11 \
				'chcp 65001 >nul & mkdir "%USERPROFILE%\cxx14-hunt" 2>nul & tar -C "%USERPROFILE%\cxx14-hunt" -xf -' \
				2>/dev/null; then
			return 0
		fi
		sleep $((i * 5))
	done
	return 1
}
if reachable win11 && push_win; then
	if ! hunt_sshr win11 'if exist "%USERPROFILE%\cxx14-hunt\include\cxx14\error\error.hpp" (exit 0) else (exit 9)' >/dev/null 2>&1; then
		echo "  [transfer] win11 include/ 缺失，补传"
		for i in 1 2 3; do
			tar -C "$REPO" -cf - include | timeout 300 "${SSH[@]}" win11 \
				'chcp 65001 >nul & mkdir "%USERPROFILE%\cxx14-hunt" 2>nul & tar -C "%USERPROFILE%\cxx14-hunt" -xf -' 2>/dev/null && break
			sleep $((i * 5))
		done
	fi
	win_cl() { # label vcvars arch std srcs exe
		local label=$1 vcvars=$2 arch=$3 std=$4 srcs=$5 exe=$6
		local log="$LOG/platform-$label.log"
		if hunt_sshr win11 "chcp 65001 >nul & cd /d %USERPROFILE%\\cxx14-hunt && \
			call \"$VCVARS\\$vcvars\" >nul 2>&1 && \
			cl /nologo /utf-8 /std:$std /EHsc /O2 /W4 /I include $srcs /Fe:$exe" \
				>"$log" 2>&1; then
			record "$label" cl "/utf-8 /std:$std /O2 /$arch" 0
		else
			record "$label" cl "/utf-8 /std:$std /O2 /$arch" 1
			tail -6 "$log" | sed 's/^/    /'
		fi
	}
	win_run() { # label exe
		local label=$1 exe=$2
		if hunt_sshr win11 "cd /d %USERPROFILE%\\cxx14-hunt && if exist $exe ($exe) else (exit 9)" \
				>"$LOG/platform-$label-run.log" 2>&1; then
			record "$label-run" cl run 0
			tail -2 "$LOG/platform-$label-run.log" | sed 's/^/    /'
		else
			record "$label-run" cl run 1
		fi
	}
	win_cl win11-msvc-x64-cxx14 vcvars64.bat x64 c++14 \
		'_hunt\\error\\hunt_exception_ptr.cpp' ep.exe
	win_run win11-msvc-x64-cxx14 ep.exe
	win_cl win11-msvc-x64-cxx17 vcvars64.bat x64 c++17 \
		'_hunt\\error\\hunt_exception_ptr.cpp' ep17.exe
	win_run win11-msvc-x64-cxx17 ep17.exe
	win_cl win11-msvc-x64-cxx14-ec vcvars64.bat x64 c++14 \
		'_hunt\\error\\hunt_error_code.cpp _hunt\\error\\hunt_error_code_tu.cpp' ec.exe
	win_run win11-msvc-x64-cxx14-ec ec.exe
	win_cl win11-msvc-x64-cxx14-en vcvars64.bat x64 c++14 \
		'_hunt\\error\\hunt_errno_matrix.cpp' en.exe
	win_run win11-msvc-x64-cxx14-en en.exe
	win_cl win11-msvc-Win32-cxx14 vcvars32.bat Win32 c++14 \
		'_hunt\\error\\hunt_exception_ptr.cpp' ep32.exe
	win_run win11-msvc-Win32-cxx14 ep32.exe
	win_cl win11-msvc-Win32-cxx14-en vcvars32.bat Win32 c++14 \
		'_hunt\\error\\hunt_errno_matrix.cpp' en32.exe
	win_run win11-msvc-Win32-cxx14-en en32.exe
else
	infra_fail win11 "harness 传输失败（ssh 不可达/超时）"
fi

echo ""
echo "=== 汇总：PASS $pass / FAIL $fail / INFRA-SKIP $infrafail ==="
[ "${#summary[@]}" -eq 0 ] || printf 'FAILED: %s\n' "${summary[*]}"
[ "${#infra[@]}" -eq 0 ] || printf 'INFRA: %s\n' "${infra[*]}"
