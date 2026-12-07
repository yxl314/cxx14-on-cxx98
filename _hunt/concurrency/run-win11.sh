#!/bin/bash
# run-win11.sh —— win11(MSVC14.51/Ninja) 只跑 concurrency 测试目标 + ctest -R concurrency。
set -u
WT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$WT/_hunt/concurrency/results"; mkdir -p "$OUT"
LABEL="${1:-concurrency-win11-msvc-x64}"
SSH="ssh -F $HOME/.ssh/config -o BatchMode=yes -o ConnectTimeout=10 win11"
TARGETS=$(cat "$WT/_hunt/concurrency/win-targets.txt")
WIN_HOME=$($SSH "echo %USERPROFILE%" 2>/dev/null | tr -d '\r' | tail -1)
DST="$WIN_HOME\\cxx14-hunt\\$LABEL"
echo "[win] $LABEL dst=$DST"
$SSH "if not exist \"$DST\" mkdir \"$DST\"" >/dev/null 2>&1
git -C "$WT" archive --format=tar HEAD | $SSH "cd /d \"$DST\" && tar -xf -" || { echo "RESULT $LABEL snapshot=FAIL"; exit 1; }
VC="call \"D:\\Program Files\\Microsoft Visual Studio\\VC\\Auxiliary\\Build\\vcvars64.bat\" >nul 2>&1"
CM="\"D:\\Program Files\\msys2\\mingw64\\bin\\cmake.exe\""
$SSH "chcp 65001 >nul & cd /d \"$DST\" && $VC && $CM -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl -DCMAKE_CXX_FLAGS=\"/utf-8\" > cfg.log 2>&1 && $CM --build build -j 4 --target $TARGETS > build.log 2>&1" > "$OUT/$LABEL.build.raw" 2>&1
BRC=$?
echo "BUILD_RC=$BRC" >> "$OUT/$LABEL.raw"
$SSH "chcp 65001 >nul & cd /d \"$DST\\build\" && $VC && \"D:\\Program Files\\msys2\\mingw64\\bin\\ctest.exe\" -R concurrency --output-on-failure --timeout 300 -j 2 > ctest.log 2>&1" > "$OUT/$LABEL.ctest.raw" 2>&1
CRC=$?
echo "CTEST_RC=$CRC" >> "$OUT/$LABEL.raw"
tr -d '\r' < "$OUT/$LABEL.raw" | grep -E "BUILD_RC|CTEST_RC" | tail -2
$SSH "cd /d \"$DST\\build\" && findstr /C:\"tests passed\" /C:\"tests failed\" ctest.log" 2>/dev/null | tr -d '\r' | tail -1 | tee "$OUT/$LABEL.txt"
