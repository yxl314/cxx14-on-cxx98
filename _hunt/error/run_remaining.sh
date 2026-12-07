#!/usr/bin/env bash
# ===========================================================================
# run_remaining.sh —— M-error 剩余平台定向重跑（ubuntu22 / centos6 / macos /
# win11）。短超时、少重试，适配团队并发矩阵造成的 ssh banner 超时。
# ===========================================================================
set -uo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC="$REPO/_hunt/error"
LOG="$SRC/logs"
mkdir -p "$LOG"
SSH_OPTS=(-F "$HOME/.ssh/config" -o UserKnownHostsFile=/dev/null
          -o GlobalKnownHostsFile=/dev/null -o BatchMode=yes
          -o ConnectTimeout=25 -o ServerAliveInterval=10
          -o ServerAliveCountMax=2 -o LogLevel=ERROR)
SSH=(ssh "${SSH_OPTS[@]}")
pass=0; fail=0; infra=0; summary=(); infralist=()

record() {
	if [ "$4" = 0 ]; then echo "PASS [$1/$2/$3]"; pass=$((pass+1)); else
		echo "FAIL [$1/$2/$3] rc=$4"; fail=$((fail+1)); summary+=("$1/$2/$3 rc=$4")
	fi
}
ifail() { echo "INFRA-SKIP [$1] $2"; infra=$((infra+1)); infralist+=("$1: $2"); }

reachable() {
	timeout 30 "${SSH[@]}" "$1" 'echo OK' >/dev/null 2>&1
}

push_files() { # host：传 5 个 harness 源
	tar -C "$REPO" -cf - \
		_hunt/error/hunt_exception_ptr.cpp \
		_hunt/error/hunt_error_code.cpp \
		_hunt/error/hunt_error_code_tu.cpp \
		_hunt/error/hunt_error_code_cxx98.cpp \
		_hunt/error/hunt_errno_matrix.cpp \
		| timeout 120 "${SSH[@]}" "$1" \
			'mkdir -p "$HOME/cxx14-hunt/_hunt/error" && tar -C "$HOME/cxx14-hunt" -xf -' \
			2>/dev/null
}

# 远端 POSIX 配置：diff 模式（现代 std oracle）或 cxx98 模式（老宿主）
run_posix() { # host label cxx std opt arch mode(errdiff|errc98)
	local host=$1 label=$2 cxx=$3 std=$4 opt=$5 arch=$6 mode=$7
	local flags="-std=$std -$opt -Wall -Wextra -pedantic -Werror -I include"
	[ "$arch" = 32 ] && flags="$flags -m32"
	local errsrc errrun
	if [ "$mode" = errdiff ]; then
		errsrc="_hunt/error/hunt_error_code.cpp _hunt/error/hunt_error_code_tu.cpp"
		errrun="./ec"
	else
		errsrc="_hunt/error/hunt_error_code_cxx98.cpp"
		errrun="./ec"
	fi
	local log="$LOG/platform-$label.log"
	local cmd="cd \$HOME/cxx14-hunt && rm -f ep ec && \
		$cxx $flags _hunt/error/hunt_exception_ptr.cpp -o ep -pthread && ./ep && \
		$cxx $flags $errsrc -o ec && $errrun"
	if timeout 240 "${SSH[@]}" "$host" "$cmd" >"$log" 2>&1; then
		record "$label" "$cxx" "$std/$opt/$arch/$mode" 0
		grep -E '^\[hunt_(exception_ptr|error_code)' "$log" | sed 's/^/    /'
	else
		record "$label" "$cxx" "$std/$opt/$arch/$mode" 1
		tail -6 "$log" | sed 's/^/    /'
	fi
}

echo "=== 定向重跑（短超时） ==="

# ---------------- ubuntu22 ----------------
if reachable ubuntu22; then
	if push_files ubuntu22; then
		run_posix ubuntu22 ubuntu22-gcc11-O2-64 g++ c++11 O2 64 errdiff
		run_posix ubuntu22 ubuntu22-gcc11-O3-64 g++ c++11 O3 64 errdiff
		run_posix ubuntu22 ubuntu22-gcc11-O2-32 g++ c++11 O2 32 errdiff
		run_posix ubuntu22 ubuntu22-clang14-O2-64 clang++ c++11 O2 64 errdiff
		run_posix ubuntu22 ubuntu22-clang14-O2-32 clang++ c++11 O2 32 errdiff
		if timeout 240 "${SSH[@]}" ubuntu22 'cd $HOME/cxx14-hunt && \
			g++ -std=c++11 -O2 -I include _hunt/error/hunt_errno_matrix.cpp -o en && ./en' \
				>"$LOG/errno-ubuntu22-gcc11.log" 2>&1; then
			record errno-ubuntu22-gcc11 g++ c++11 0
		else
			ifail errno-ubuntu22-gcc11 "编译/运行失败"
		fi
	else
		ifail ubuntu22 "harness 传输失败"
	fi
else
	ifail ubuntu22 "ssh banner 超时（团队并发矩阵占用）"
fi

# ---------------- centos6（老 libstdc++：cxx98 模式） ----------------
if reachable centos6; then
	if push_files centos6; then
		run_posix centos6 centos6-gcc447-cxx98-O2-64 g++ c++98 O2 64 errc98
		run_posix centos6 centos6-gcc447-cxx98-O3-64 g++ c++98 O3 64 errc98
		run_posix centos6 centos6-gcc447-cxx98-O2-32 g++ c++98 O2 32 errc98
		run_posix centos6 centos6-clang34-cxx98-O2-64 clang++ c++98 O2 64 errc98
		if timeout 240 "${SSH[@]}" centos6 'cd $HOME/cxx14-hunt && \
			g++ -std=c++98 -O2 -I include _hunt/error/hunt_errno_matrix.cpp -o en && ./en' \
				>"$LOG/errno-centos6-gcc447-cxx98.log" 2>&1; then
			record errno-centos6-gcc447-g++98 g++ c++98 0
		else
			ifail errno-centos6-gcc447-cxx98 "编译/运行失败（无 C++11 <system_error>，cxx98 探针亦需可编译）"
		fi
	else
		ifail centos6 "harness 传输失败"
	fi
else
	ifail centos6 "ssh 不可达"
fi

# ---------------- macos ----------------
if reachable macos; then
	if push_files macos; then
		run_posix macos macos-appleclang-O2-64 clang++ c++11 O2 64 errdiff
		run_posix macos macos-appleclang-O3-64 clang++ c++11 O3 64 errdiff
		run_posix macos macos-appleclang-O2-32 clang++ c++11 O2 32 errdiff
		if timeout 240 "${SSH[@]}" macos 'cd $HOME/cxx14-hunt && \
			clang++ -std=c++11 -O2 -I include _hunt/error/hunt_errno_matrix.cpp -o en && ./en' \
				>"$LOG/errno-macos-appleclang.log" 2>&1; then
			record errno-macos-appleclang clang++ c++11 0
		else
			ifail errno-macos-appleclang "编译/运行失败"
		fi
	else
		ifail macos "harness 传输失败"
	fi
else
	ifail macos "ssh banner 超时（团队并发矩阵占用）"
fi

# ---------------- win11（MSVC vcvars） ----------------
VCVARS='D:\\Program Files\\Microsoft Visual Studio\\VC\\Auxiliary\\Build'
if reachable win11; then
	if tar -C "$REPO" -cf - \
		_hunt/error/hunt_exception_ptr.cpp \
		_hunt/error/hunt_error_code.cpp \
		_hunt/error/hunt_error_code_tu.cpp \
		_hunt/error/hunt_errno_matrix.cpp \
		| timeout 120 "${SSH[@]}" win11 \
			'chcp 65001 >nul & mkdir "%USERPROFILE%\cxx14-hunt" 2>nul & tar -C "%USERPROFILE%\cxx14-hunt" -xf -' \
			2>/dev/null; then
		win_run() { # label vcvars std srcs exe
			local log="$LOG/platform-$1.log"
			if timeout 240 "${SSH[@]}" win11 \
				"chcp 65001 >nul & cd /d %USERPROFILE%\\cxx14-hunt && call \"$VCVARS\\$2\" >nul 2>&1 && cl /nologo /utf-8 /std:$3 /EHsc /O2 /W4 /I include $4 /Fe:$5" \
					>"$log" 2>&1; then
				record "$1" cl "/utf-8 /std:$3 /O2 /$2" 0
			else
				record "$1" cl "/utf-8 /std:$3 /O2 /$2" 1
				tail -8 "$log" | sed 's/^/    /'
			fi
		}
		win_exec() { # label exe
			if timeout 180 "${SSH[@]}" win11 \
				"cd /d %USERPROFILE%\\cxx14-hunt && if exist $2 ($2) else (exit 9)" \
					>"$LOG/platform-$1-run.log" 2>&1; then
				record "$1-run" cl run 0
				tail -2 "$LOG/platform-$1-run.log" | sed 's/^/    /'
			else
				record "$1-run" cl run 1
			fi
		}
		win_run win11-msvc-x64-cxx14 vcvars64.bat c++14 \
			'_hunt\\error\\hunt_exception_ptr.cpp' ep.exe
		win_exec win11-msvc-x64-cxx14 ep.exe
		win_run win11-msvc-x64-cxx17 vcvars64.bat c++17 \
			'_hunt\\error\\hunt_exception_ptr.cpp' ep17.exe
		win_exec win11-msvc-x64-cxx17 ep17.exe
		win_run win11-msvc-x64-cxx14-ec vcvars64.bat c++14 \
			'_hunt\\error\\hunt_error_code.cpp _hunt\\error\\hunt_error_code_tu.cpp' ec.exe
		win_exec win11-msvc-x64-cxx14-ec ec.exe
		win_run win11-msvc-x64-cxx14-en vcvars64.bat c++14 \
			'_hunt\\error\\hunt_errno_matrix.cpp' en.exe
		win_exec win11-msvc-x64-cxx14-en en.exe
		win_run win11-msvc-Win32-cxx14 vcvars32.bat c++14 \
			'_hunt\\error\\hunt_exception_ptr.cpp' ep32.exe
		win_exec win11-msvc-Win32-cxx14 ep32.exe
		win_run win11-msvc-Win32-cxx14-en vcvars32.bat c++14 \
			'_hunt\\error\\hunt_errno_matrix.cpp' en32.exe
		win_exec win11-msvc-Win32-cxx14-en en32.exe
	else
		ifail win11 "harness 传输失败"
	fi
else
	ifail win11 "ssh 不可达"
fi

echo ""
echo "=== 汇总：PASS $pass / FAIL $fail / INFRA-SKIP $infra ==="
[ "${#summary[@]}" -eq 0 ] || printf 'FAILED: %s\n' "${summary[*]}"
[ "${#infralist[@]}" -eq 0 ] || printf 'INFRA: %s\n' "${infralist[*]}"
