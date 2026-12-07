#!/bin/bash
# =============================================================================
# run_win11_chrono.sh <label> <config> <arch>
#   Windows/MSVC（win11）chrono 专用矩阵执行器（基于 _matrix/run_win11.sh 的
#   Ninja + vcvars 方案，只构建 chrono 用例与狩猎探针）。
#
#   config : Release | Debug | O1 | O2（MSVC 无 /O3，O3→/O2）
#   arch   : x64 | Win32
#
# 传输：git archive HEAD | ssh tar（快照 = 分支 hunt/chrono 的 HEAD，含 _hunt）
# 结果：_hunt/chrono/results/<label>.txt
# =============================================================================
set -uo pipefail

LABEL="${1:?label}"; REQ_CONFIG="${2:-Release}"; ARCH="${3:-x64}"
WT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT="$WT/_hunt/chrono/results"
mkdir -p "$OUT"
SSH="ssh -F $HOME/.ssh/config -o BatchMode=yes -o ConnectTimeout=10 win11"
WIN_HOME=$($SSH "echo %USERPROFILE%" 2>/dev/null | tr -d '\r' | tail -1)
WIN_BASE="${CXX14_WIN_BASE:-$WIN_HOME\\cxx14-chrono-hunt}"
DST="$WIN_BASE\\$LABEL"
VCVARS="D:\\Program Files\\Microsoft Visual Studio\\VC\\Auxiliary\\Build"

case "$ARCH" in
  x64)   VCVARS_BAT="vcvars64.bat" ;;
  Win32) VCVARS_BAT="vcvars32.bat" ;;
  *) echo "未知 arch: $ARCH" >&2; exit 2 ;;
esac
case "$REQ_CONFIG" in
  Debug) CONFIG=Debug; OPTFLAGS="" ;;
  Release) CONFIG=Release; OPTFLAGS="" ;;
  O1) CONFIG=Release; OPTFLAGS="/O1" ;;
  O2) CONFIG=Release; OPTFLAGS="/O2" ;;
  *) echo "未知 config: $REQ_CONFIG" >&2; exit 2 ;;
esac

LOG="$OUT/$LABEL.txt"
: > "$LOG"
log() { echo "$@" | tee -a "$LOG"; }

log "=== $LABEL win11 MSVC config=$REQ_CONFIG arch=$ARCH ($(date -Is)) ==="

$SSH "if not exist \"$DST\" mkdir \"$DST\"" >/dev/null 2>&1 || true
if ! git -C "$WT" archive --format=tar HEAD | $SSH "cd /d \"$DST\" && tar -xf - && echo TAR_OK" >/dev/null 2>&1; then
  log "SNAPSHOT_FAIL"; exit 1
fi
log "SNAPSHOT=OK"

# 配置 + 只构建 chrono 目标 + ctest -R chrono + cl 探针应用
$SSH "chcp 65001 >nul & cd /d \"$DST\" && \
  call \"$VCVARS\\$VCVARS_BAT\" >nul 2>&1 && \
  cmake -S . -B build -G Ninja \
    -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl \
    -DCMAKE_BUILD_TYPE=$CONFIG -DCMAKE_CXX_FLAGS=\"$OPTFLAGS\" \
    -DCXX14_ENABLE_INFRA_TESTS=ON > cfg.log 2>&1 && echo CFG_OK" > "$OUT/$LABEL.cfg" 2>&1
log "CONFIG_RC=$?"
grep -q CFG_OK "$OUT/$LABEL.cfg" || { log "CONFIG_FAIL"; tail -10 "$OUT/$LABEL.cfg" | tee -a "$LOG"; exit 1; }

# chrono 目标列表：cmake --build ... --target help（Ninja 也支持）后本地过滤
TARGETS=$($SSH "chcp 65001 >nul & cd /d \"$DST\" && call \"$VCVARS\\$VCVARS_BAT\" >nul 2>&1 && cmake --build build --target help 2>nul" 2>/dev/null \
  | tr -d '\r' | grep -oE 'cxx14_test_[A-Za-z0-9_]*chrono[A-Za-z0-9_]*' | sort -u | tr '\n' ' ')
log "CHRONO_TARGETS=$(echo $TARGETS | wc -w)"

$SSH "chcp 65001 >nul & cd /d \"$DST\" && \
  call \"$VCVARS\\$VCVARS_BAT\" >nul 2>&1 && \
  cmake --build build --target $TARGETS -j 2 > build.log 2>&1 && echo BUILD_OK" > "$OUT/$LABEL.build" 2>&1
log "BUILD_RC=$?"
grep -q BUILD_OK "$OUT/$LABEL.build" || { log "BUILD_FAIL"; grep -E "error C|error:" "$OUT/$LABEL.build" 2>/dev/null | head -8 | tee -a "$LOG"; exit 1; }
log "BUILD_WARNINGS=$(grep -c 'warning C' "$OUT/$LABEL.build" 2>/dev/null || echo 0)"

$SSH "chcp 65001 >nul & cd /d \"$DST\" && ctest --test-dir build -C $CONFIG -R chrono -j 2 -V 2>&1" > "$OUT/$LABEL.ctest" 2>&1
log "CTEST_RC=$?"
grep -E "tests passed|tests failed|Failed" "$OUT/$LABEL.ctest" | tail -3 | tee -a "$LOG"

# ---- 狩猎探针：cl /std:c++14 /EHsc /utf-8 /W4 ----
for probe in hunt_clock hunt_diff hunt_extra; do
  $SSH "chcp 65001 >nul & cd /d \"$DST\" && \
    call \"$VCVARS\\$VCVARS_BAT\" >nul 2>&1 && \
    cl /nologo /std:c++14 /EHsc /utf-8 /W4 /O2 /Iinclude _hunt\\chrono\\$probe.cpp /Fe:$probe.exe > $probe.build.log 2>&1 && \
    $probe.exe > $probe.out 2>&1 && echo PROBE_OK" > "$OUT/$LABEL.$probe.txt" 2>&1
  rc=$?
  log "PROBE_${probe}_RC=$rc"
  tail -2 "$OUT/$LABEL.$probe.txt" | tee -a "$LOG"
done

# ---- clock 探针 Win32 版（x86 32 位也跑）----
log "=== $LABEL end ($(date -Is)) ==="
