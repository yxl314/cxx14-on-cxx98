#!/usr/bin/env bash
# M-iterator 6 平台矩阵（远端编译运行；ubuntu22 视可达性）。
set -uo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
LOG="$REPO/_hunt/iterator/logs"
SSH_OPTS=(-F "$HOME/.ssh/config" -o UserKnownHostsFile=/dev/null -o GlobalKnownHostsFile=/dev/null -o BatchMode=yes -o ConnectTimeout=30 -o LogLevel=ERROR)
SSH=(ssh "${SSH_OPTS[@]}")
pass=0; fail=0; infra=0; summary=(); infralist=()
record(){ if [ "$4" = 0 ]; then echo "PASS [$1/$2/$3]"; pass=$((pass+1)); else echo "FAIL [$1/$2/$3] rc=$4"; fail=$((fail+1)); summary+=("$1/$2/$3"); fi; }
ifail(){ echo "INFRA-SKIP [$1] $2"; infra=$((infra+1)); infralist+=("$1: $2"); }
reachable(){ timeout 30 "${SSH[@]}" "$1" 'echo OK' >/dev/null 2>&1; }
push_all(){ # host dir
	tar -C "$REPO" -cf - include _hunt/iterator/hunt_iterator.cpp \
		| timeout 180 "${SSH[@]}" "$1" "mkdir -p \$HOME/$2/_hunt/iterator && tar -C \$HOME/$2 -xf -" 2>/dev/null
}
posix_cfg(){ # host label cxx std opt arch extra
	local host=$1 label=$2 cxx=$3 std=$4 opt=$5 arch=$6 extra=${7:-}
	local flags="-std=$std -$opt -Wall -Wextra -pedantic -Werror -I include $extra"
	[ "$arch" = 32 ] && flags="$flags -m32"
	local log="$LOG/platform-$label.log"
	if timeout 300 "${SSH[@]}" "$host" "cd \$HOME/cxx14-it-hunt && $cxx $flags _hunt/iterator/hunt_iterator.cpp -o itc && ./itc" >"$log" 2>&1; then
		record "$label" "$cxx" "$std/$opt/$arch" 0; grep -E '^\[hunt_iterator' "$log" | tail -1 | sed 's/^/    /'
	else
		record "$label" "$cxx" "$std/$opt/$arch" 1; tail -4 "$log" | sed 's/^/    /'
	fi
}
echo "=== M-iterator 平台矩阵 ==="
POSIX=()
for host in ubuntu16 centos6 macos; do
	if ! reachable "$host"; then ifail "$host" "ssh 不可达"; continue; fi
	if ! push_all "$host" cxx14-it-hunt; then ifail "$host" "传输失败"; continue; fi
	POSIX+=("$host")
done
have(){ [[ " ${POSIX[*]} " == *" $1 "* ]]; }
if have ubuntu16; then
	posix_cfg ubuntu16 ubuntu16-gcc54-cxx11-O2 g++ c++11 O2 64
	posix_cfg ubuntu16 ubuntu16-gcc54-cxx11-O3 g++ c++11 O3 64
	posix_cfg ubuntu16 ubuntu16-clang38-cxx11-O2 clang++ c++11 O2 64
	posix_cfg ubuntu16 ubuntu16-gcc54-cxx11-O2-32 g++ c++11 O2 32
fi
if have centos6; then
	posix_cfg centos6 centos6-gcc447-cxx98-O2 g++ c++98 O2 64
	posix_cfg centos6 centos6-gcc447-cxx0x-O2 g++ c++0x O2 64
	posix_cfg centos6 centos6-clang34-cxx98-O2 clang++ c++98 O2 64
fi
if have macos; then
	posix_cfg macos macos-clang-cxx11-O2 clang++ c++11 O2 64
	posix_cfg macos macos-clang-cxx14-O2 clang++ c++14 O2 64
	posix_cfg macos macos-clang-cxx98-O2 clang++ c++98 O2 64
fi
# ---------------- win11 ----------------
V='D:\\Program Files\\Microsoft Visual Studio\\VC\\Auxiliary\\Build'
if reachable win11; then
	if tar -C "$REPO" -cf - include _hunt/iterator/hunt_iterator.cpp \
		| timeout 180 "${SSH[@]}" win11 'chcp 65001 >nul & md "%USERPROFILE%\cxx14-it-hunt" 2>nul & tar -C "%USERPROFILE%\cxx14-it-hunt" -xf -' 2>/dev/null; then
		win_cfg(){ local label=$1 std=$2; local log="$LOG/platform-$label.log"
			if timeout 400 "${SSH[@]}" win11 "chcp 65001 >nul & cd /d %USERPROFILE%\\cxx14-it-hunt && call \"$V\\vcvars64.bat\" >nul 2>&1 && cl /nologo /utf-8 /std:$std /EHsc /O2 /W4 /I include _hunt\\iterator\\hunt_iterator.cpp /Fe:it.exe && it.exe" >"$log" 2>&1; then
				record "$label" cl "/std:$std /O2 /x64" 0; grep -E '^\[hunt_iterator' "$log" | tail -1 | sed 's/^/    /'
			else record "$label" cl "/std:$std /O2 /x64" 1; tail -6 "$log" | sed 's/^/    /'; fi }
		win_cfg win11-msvc-x64-cxx14 c++14
		win_cfg win11-msvc-x64-cxx17 c++17
	else ifail win11 "传输失败"; fi
else ifail win11 "ssh 不可达"; fi
# ---------------- ubuntu22 ----------------
if reachable ubuntu22; then
	if push_all ubuntu22 cxx14-it-hunt; then
		posix_cfg ubuntu22 ubuntu22-gcc11-cxx14-O2 g++ c++14 O2 64
		posix_cfg ubuntu22 ubuntu22-clang14-cxx14-O2 clang++ c++14 O2 64
	else ifail ubuntu22 "传输失败"; fi
else ifail ubuntu22 "ssh banner 超时/不可达（团队并发矩阵占用）"; fi
echo ""; echo "=== 汇总：PASS $pass / FAIL $fail / INFRA-SKIP $infra ==="
[ "${#summary[@]}" -eq 0 ] || printf 'FAILED: %s\n' "${summary[*]}"
[ "${#infralist[@]}" -eq 0 ] || printf 'INFRA: %s\n' "${infralist[*]}"
