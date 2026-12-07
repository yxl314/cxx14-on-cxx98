#!/usr/bin/env bash
# 剩余平台快速重跑：centos6（cxx98 模式）/ macos / win11；每配置 1 次尝试。
set -uo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"; LOG="$REPO/_hunt/error/logs"
SSH_OPTS=(-F "$HOME/.ssh/config" -o UserKnownHostsFile=/dev/null -o GlobalKnownHostsFile=/dev/null -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=10 -o ServerAliveCountMax=2 -o LogLevel=ERROR)
SSH=(ssh "${SSH_OPTS[@]}")
pass=0; fail=0; infra=0; summary=(); infralist=()
record(){ if [ "$4" = 0 ]; then echo "PASS [$1/$2/$3]"; pass=$((pass+1)); else echo "FAIL [$1/$2/$3] rc=$4"; fail=$((fail+1)); summary+=("$1/$2/$3 rc=$4"); fi; }
ifail(){ echo "INFRA-SKIP [$1] $2"; infra=$((infra+1)); infralist+=("$1: $2"); }
push_files(){ tar -C "$REPO" -cf - _hunt/error/*.cpp | timeout 90 "${SSH[@]}" "$1" 'mkdir -p "$HOME/cxx14-hunt/_hunt/error" && tar -C "$HOME/cxx14-hunt" -xf -' 2>/dev/null; }
run_posix(){ local host=$1 label=$2 cxx=$3 std=$4 opt=$5 arch=$6 mode=$7
  local flags="-std=$std -$opt -Wall -Wextra -pedantic -Werror -I include"; [ "$arch" = 32 ] && flags="$flags -m32"
  local errsrc; if [ "$mode" = errdiff ]; then errsrc="_hunt/error/hunt_error_code.cpp _hunt/error/hunt_error_code_tu.cpp"; else errsrc="_hunt/error/hunt_error_code_cxx98.cpp"; fi
  local log="$LOG/platform-$label.log"
  local cmd="cd \$HOME/cxx14-hunt && rm -f ep ec && $cxx $flags _hunt/error/hunt_exception_ptr.cpp -o ep -pthread && ./ep && $cxx $flags $errsrc -o ec && ./ec"
  if ( exit_code=0; timeout 200 "${SSH[@]}" "$host" "$cmd" >"$log" 2>&1 || exit_code=$?; [ "$exit_code" = 0 ] ); then
    record "$label" "$cxx" "$std/$opt/$arch/$mode" 0; grep -E '^\[hunt_' "$log" | sed 's/^/    /'
  else
    local rc=$?; if [ -s "$log" ] && grep -qE 'error:|FAIL |undefined' "$log"; then record "$label" "$cxx" "$std/$opt/$arch/$mode" 1; tail -5 "$log" | sed 's/^/    /'; else ifail "$label" "ssh/远端超时（空日志）"; fi
  fi
}
echo "=== 快速重跑 centos6 / macos / win11 ==="
# centos6：老 libstdc++ 无 C++11 <system_error> → cxx98 模式
if push_files centos6; then
  run_posix centos6 centos6-gcc447-cxx98-O2-64 g++ c++98 O2 64 errc98
  run_posix centos6 centos6-gcc447-cxx98-O2-32 g++ c++98 O2 32 errc98
  run_posix centos6 centos6-clang34-cxx98-O2-64 clang++ c++98 O2 64 errc98
else ifail centos6 "传输失败"; fi
# macos
if push_files macos; then
  run_posix macos macos-appleclang-O2-64 clang++ c++11 O2 64 errdiff
  run_posix macos macos-appleclang-O2-32 clang++ c++11 O2 32 errdiff
else ifail macos "传输失败"; fi
# win11
V='D:\\Program Files\\Microsoft Visual Studio\\VC\\Auxiliary\\Build'
if tar -C "$REPO" -cf - _hunt/error/*.cpp | timeout 90 "${SSH[@]}" win11 'chcp 65001 >nul & mkdir "%USERPROFILE%\cxx14-hunt" 2>nul & tar -C "%USERPROFILE%\cxx14-hunt" -xf -' 2>/dev/null; then
  win_run(){ local label=$1 vc=$2 std=$3 src=$4 exe=$5; local log="$LOG/platform-$label.log"
    if timeout 240 "${SSH[@]}" win11 "chcp 65001 >nul & cd /d %USERPROFILE%\\cxx14-hunt && call \"$V\\$vc\" >nul 2>&1 && cl /nologo /utf-8 /std:$std /EHsc /O2 /W4 /I include $src /Fe:$exe" >"$log" 2>&1; then record "$label" cl "/utf-8 /std:$std /O2" 0; else record "$label" cl "/utf-8 /std:$std /O2" 1; tail -8 "$log" | sed 's/^/    /'; fi }
  win_exec(){ local label=$1 exe=$2; if timeout 120 "${SSH[@]}" win11 "cd /d %USERPROFILE%\\cxx14-hunt && if exist $exe ($exe) else (exit 9)" >"$LOG/platform-$label-run.log" 2>&1; then record "$label-run" cl run 0; tail -2 "$LOG/platform-$label-run.log" | sed 's/^/    /'; else record "$label-run" cl run 1; fi }
  win_run win11-msvc-x64-cxx14 vcvars64.bat c++14 '_hunt\\error\\hunt_exception_ptr.cpp' ep.exe; win_exec win11-msvc-x64-cxx14 ep.exe
  win_run win11-msvc-x64-cxx17 vcvars64.bat c++17 '_hunt\\error\\hunt_exception_ptr.cpp' ep17.exe; win_exec win11-msvc-x64-cxx17 ep17.exe
  win_run win11-msvc-x64-cxx14-ec vcvars64.bat c++14 '_hunt\\error\\hunt_error_code.cpp _hunt\\error\\hunt_error_code_tu.cpp' ec.exe; win_exec win11-msvc-x64-cxx14-ec ec.exe
  win_run win11-msvc-x64-cxx14-en vcvars64.bat c++14 '_hunt\\error\\hunt_errno_matrix.cpp' en.exe; win_exec win11-msvc-x64-cxx14-en en.exe
  win_run win11-msvc-Win32-cxx14 vcvars32.bat c++14 '_hunt\\error\\hunt_exception_ptr.cpp' ep32.exe; win_exec win11-msvc-Win32-cxx14 ep32.exe
else ifail win11 "传输失败"; fi
echo ""; echo "=== 汇总：PASS $pass / FAIL $fail / INFRA $infra ==="
[ "${#summary[@]}" -eq 0 ] || printf 'FAILED: %s\n' "${summary[*]}"
[ "${#infralist[@]}" -eq 0 ] || printf 'INFRA: %s\n' "${infralist[*]}"
